#include "poisson_multigrid.h"
#include <fstream>
using namespace std;


int main()
{
  int L = 8, n_smooth=3;   // L must be a power of 2 for multigrid
  double accuracy = 1e-6;

  poisson_multigrid<double>::matrix_type rho;
  poisson_multigrid<double>::init_matrix( rho, L+2, L+2);

  // unit point charge at the center (0.5, 0.5), which lies between grid points
  // for even L: spread it over the 4 surrounding cells
  double h = 1.0 / (L + 1);
  for (int i = L / 2; i <= L / 2 + 1; i++)
    for (int j = L / 2; j <= L / 2 + 1; j++)
      rho[i][j] = 0.25 / (h * h);

  poisson_multigrid<double> pmg(rho, accuracy, L, n_smooth);
  clock_t t0 = clock();
  pmg.execute();
  clock_t t1 = clock();
  cout << " CPU time = " << double(t1 - t0) / CLOCKS_PER_SEC
       << " sec" << endl;

  // write potential to file
  ofstream file("poisson_multigrid.data");
  for (int i = 0; i < L + 2; i++) {
    double x = i * pmg.get_h();
    for (int j = 0; j < L + 2; j++) {
      double y = j * pmg.get_h();
      file << x << '\t' << y << '\t' << pmg.get_psi()[i][j] << '\n';
    }
    file << '\n';
  }
  file.close();
  cout << " Potential in file poisson_multigrid.data" << endl;
}
