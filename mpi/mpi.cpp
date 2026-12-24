#include <mpi.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

struct Config {
  double t0 = 0;   // начало расчета в секундах
  double t1 = 10;  // конец расчета в секундах
  double Lx = 2.0; // длина области по x
  double Ly = 1.0; // длина области по y
  int Nx = 100;    // количество узлов по x
  int Ny = 50;     // количество узлов по y
  int N = 1000;    // количество шагов по времени
  double a = 0.1;  // параметр температуропроводности (коэффициент a*a)
  bool debug = false;
  string filename;
};

double u_exact(double t, double x, double y, double Lx, double Ly) {
  return (1.0 + t) * cos(x * M_PI / Lx) * sin(y * M_PI / Ly);
}

double f(double t, double x, double y, double a, double Lx, double Ly) {
  return (1 + a * a * (1 + t) * M_PI * M_PI * (1 / (Lx * Lx) + 1 / (Ly * Ly))) *
         cos(x * M_PI / Lx) * sin(y * M_PI / Ly);
}

void relax(double *&U, Config &cfg, int rank, int size, int rows, int first) {
  double t0 = cfg.t0;
  double t1 = cfg.t1;
  double Lx = cfg.Lx;
  double Ly = cfg.Ly;
  int Nx = cfg.Nx;
  int Ny = cfg.Ny;
  int N = cfg.N;
  double a = cfg.a;
  double tau = (t1 - t0) / N;
  double hx = Lx / (Nx - 1);
  double hy = Ly / (Ny - 1);
  double rx = (a * a * tau) / (hx * hx);
  double ry = (a * a * tau) / (hy * hy);
  double r0 = 1 - 2 * rx - 2 * ry;
  double *U_next = new double[size_t(rows + 2) * Nx]{};

  int prev = rank == 0 ? MPI_PROC_NULL : rank - 1;
  int next = rank == size - 1 ? MPI_PROC_NULL : rank + 1;

  // Начальное состояние. Строки 0 и rows+1 — дополнительные.
  for (int j = 1; j <= rows; j++) {
    for (int i = 0; i < Nx; i++) {
      double x = i * hx;
      double y = (first + j - 1) * hy;
      U[size_t(j) * Nx + i] = u_exact(t0, x, y, Lx, Ly);
    }
  }

  double start = 0;
  if (!cfg.debug) {
    MPI_Barrier(MPI_COMM_WORLD);
    start = MPI_Wtime();
  }

  for (int n = 0; n < N; n++) {
    // Обмен строками старого слоя между лентами
    if (size > 1) {
      double *top_halo = U;
      double *bottom_halo = U + (rows + 1) * Nx;

      double *first_row = U + Nx;
      double *last_row = U + rows * Nx;

      MPI_Sendrecv(first_row, Nx, MPI_DOUBLE, prev, 0,
             bottom_halo, Nx, MPI_DOUBLE, next, 0,
             MPI_COMM_WORLD, MPI_STATUS_IGNORE);

      MPI_Sendrecv(last_row, Nx, MPI_DOUBLE, next, 1,
             top_halo, Nx, MPI_DOUBLE, prev, 1,
             MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    double tn = t0 + n * tau;
    if (cfg.debug) {
      for (int j = 1; j <= rows; j++) {
	int row = j * Nx;
        for (int i = 1; i < Nx - 1; i++) {
          double x = i * hx;
          double y = (first + j - 1) * hy;
          int k = row + i;
          U_next[k] = U[k] +
              rx * (U[k + 1] - 2 * U[k] + U[k - 1]) +
              ry * (U[k + Nx] - 2 * U[k] + U[k - Nx]) +
              tau * f(tn, x, y, a, Lx, Ly);
        }
	// Граничные условия Неймана — второго рода
	U_next[row] = (4 * U_next[row + 1] - U_next[row + 2]) / 3;
	U_next[row + Nx - 1] = (4 * U_next[row + Nx - 2] - U_next[row + Nx - 3]) / 3;
      }
    } else {
      for (int j = 1; j <= rows; j++) {
	int row = j * Nx;
        for (int i = 1; i < Nx - 1; i++) {
	  int k = row + i;
	  U_next[k] = r0 * U[k] +
	    rx * (U[k + 1] + U[k - 1]) +
	    ry * (U[k + Nx] + U[k - Nx]);
        }
	// Граничные условия Неймана — второго рода
	U_next[row] = (4 * U_next[row + 1] - U_next[row + 2]) / 3;
	U_next[row + Nx - 1] = (4 * U_next[row + Nx - 2] - U_next[row + Nx - 3]) / 3;
      }
    }


    swap(U, U_next);
  }

  if (!cfg.debug) {
    double local_elapsed = MPI_Wtime() - start;
    double elapsed = 0.0;
    MPI_Reduce(&local_elapsed, &elapsed, 1, MPI_DOUBLE, MPI_MAX, 0,
               MPI_COMM_WORLD);

    if (rank == 0) {
      double updates = double(N) * (Nx - 2) * (Ny - 2);
      double mlups = updates / (elapsed * 1e6);

      cout << "Time: " << elapsed << " s\n";
      cout << "MLUPS: " << mlups << endl;

      ofstream file(cfg.filename, ios::app);
      file << N << ";" << Nx << ";" << Ny << ";" << size << ";"
           << elapsed << ";" << mlups << endl;
      file.close();
    }
  }
  delete[] U_next;
}

void verify(double *U, Config &cfg, int rank, int size, int rows, int first) {
  double Lx = cfg.Lx;
  double Ly = cfg.Ly;
  int Nx = cfg.Nx;
  int Ny = cfg.Ny;
  int N = cfg.N;
  double t1 = cfg.t1;
  double hx = Lx / (Nx - 1);
  double hy = Ly / (Ny - 1);
  double tau = (t1 - cfg.t0) / N;
  double error_inf = 0.0;
  double error_l2 = 0.0;
  double exact_inf = 0.0;
  double exact_l2 = 0.0;

  for (int j = 1; j <= rows; j++) {
    for (int i = 0; i < Nx; i++) {
      double x = i * hx;
      double y = (first + j - 1) * hy;
      double exact = u_exact(t1, x, y, Lx, Ly);
      double numeric = U[size_t(j) * Nx + i];
      double error = abs(numeric - exact);

      error_inf = max(error_inf, error);
      error_l2 += error * error;
      exact_inf = max(exact_inf, abs(exact));
      exact_l2 += exact * exact;
    }
  }

  double global_inf = 0.0, global_l2 = 0.0;
  double global_exact_inf = 0.0, global_exact_l2 = 0.0;
  MPI_Reduce(&error_inf, &global_inf, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
  MPI_Reduce(&error_l2, &global_l2, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
  MPI_Reduce(&exact_inf, &global_exact_inf, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
  MPI_Reduce(&exact_l2, &global_exact_l2, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);

  if (rank == 0) {
    global_l2 = sqrt(hx * hy * global_l2);
    global_exact_l2 = sqrt(hx * hy * global_exact_l2);
    double relative_c = global_inf / global_exact_inf;
    double relative_l2 = global_l2 / global_exact_l2;

    cout << "C-норма: " << global_inf << endl;
    cout << "l2-норма: " << global_l2 << endl;
    cout << "Относительная C-норма: " << relative_c << endl;
    cout << "Относительная l2-норма: " << relative_l2 << endl;

    ofstream file(cfg.filename, ios::app);
    file << N << ";" << Nx << ";" << Ny << ";" << size << ";"
         << hx << ";" << hy << ";" << tau << ";"
         << global_inf << ";" << global_l2 << ";"
         << relative_c << ";" << relative_l2 << endl;
    file.close();
  }
}

void validate(Config &cfg, int rank, int size) {
  if (cfg.N <= 0 || cfg.Nx < 4 || cfg.Ny < 3 || cfg.t1 <= cfg.t0 ||
      cfg.Lx <= 0 || cfg.Ly <= 0 || cfg.a <= 0)
    throw invalid_argument("Некорректные параметры расчета");

  if (size > cfg.Ny - 2)
    throw invalid_argument("Количество процессов превышает число рабочих строк");

  double a = cfg.a;
  double T = cfg.t1 - cfg.t0;
  double Lx = cfg.Lx;
  double Ly = cfg.Ly;
  int N = cfg.N;
  int Nx = cfg.Nx;
  int Ny = cfg.Ny;
  double hx = Lx / (Nx - 1);
  double hy = Ly / (Ny - 1);
  double N_min = 2 * a * a * T * (1 / (hx * hx) + 1 / (hy * hy));

  if (N < N_min) {
    if (rank == 0) {
      cout << "Условие устойчивости нарушено" << endl;
      cout << "Размер сетки: " << Nx << "x" << Ny << endl;
      cout << "Задано временных шагов: " << N << endl;
      cout << "Минимальное количество шагов: " << N_min << endl;
    }
    throw invalid_argument("Неустойчивая разностная схема");
  } else if (rank == 0) {
    cout << "Условие устойчивости сохранено" << endl;
  }
}

void help(char *program) {
  cout << "Использование: " << program << " [параметры]\n\n"
       << "Параметры:\n"
       << "  --t0     Начальное время (0)\n"
       << "  --t1     Конечное время (10)\n"
       << "  --N      Количество шагов по времени (1000)\n"
       << "  --a      Температуропроводность (0.1)\n"
       << "  --Lx     Длина области по X (2.0)\n"
       << "  --Ly     Длина области по Y (1.0)\n"
       << "  --Nx     Количество узлов по X (100)\n"
       << "  --Ny     Количество узлов по Y (50)\n"
       << "  --debug  Включение режима отладки (0)\n"
       << "  --output Имя CSV-файла (benchmark.csv или errors.csv)\n"
       << "  -h, --help  Показать справку\n";
}

void parse(int argc, char *argv[], Config &cfg) {
  for (int i = 1; i < argc; ++i) {
    string arg = argv[i];

    if (i + 1 >= argc)
      throw invalid_argument("Нет значения для: " + arg);

    string value = argv[++i];

    if (arg == "--t0")
      cfg.t0 = stod(value);
    else if (arg == "--t1")
      cfg.t1 = stod(value);
    else if (arg == "--N")
      cfg.N = stoi(value);
    else if (arg == "--a")
      cfg.a = stod(value);
    else if (arg == "--Lx")
      cfg.Lx = stod(value);
    else if (arg == "--Ly")
      cfg.Ly = stod(value);
    else if (arg == "--Nx")
      cfg.Nx = stoi(value);
    else if (arg == "--Ny")
      cfg.Ny = stoi(value);
    else if (arg == "--debug")
      cfg.debug = value == "1";
    else if (arg == "--output")
      cfg.filename = value;
    else
      throw invalid_argument("Неизвестный аргумент: " + arg);
  }
  if (cfg.filename.empty())
    cfg.filename = cfg.debug ? "errors.csv" : "benchmark.csv";
}

int main(int argc, char *argv[]) {
  MPI_Init(&argc, &argv);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (argc == 1 || string(argv[1]) == "--help" || string(argv[1]) == "-h") {
    if (rank == 0) help(argv[0]);
    MPI_Finalize();
    return EXIT_SUCCESS;
  }

  Config cfg;
  try {
    parse(argc, argv, cfg);
    validate(cfg, rank, size);
  } catch (const exception &e) {
    if (rank == 0) cerr << "Ошибка: " << e.what() << endl;
    MPI_Finalize();
    return EXIT_FAILURE;
  }

  // Распределение рабочих строк 1..Ny-2 между процессами.
  int R = cfg.Ny - 2;
  int first = 1 + R * rank / size;
  int last = 1 + R * (rank + 1) / size;
  int rows = last - first;

  try {
    double *U = new double[(rows + 2) * cfg.Nx]{};
    relax(U, cfg, rank, size, rows, first);
    if (cfg.debug)
      verify(U, cfg, rank, size, rows, first);
    delete[] U;
  } catch (const exception &e) {
    cerr << "Ошибка процесса " << rank << ": " << e.what() << endl;
    MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
    return EXIT_FAILURE;
  }

  MPI_Finalize();
  return EXIT_SUCCESS;
}

