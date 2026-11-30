#include <pybind11/pybind11.h>
#include <pybind11/stl.h>       // automatic std::vector <-> python list / numpy array conversion
#include <pybind11/iostream.h>  // redirect std::cout so C++ output shows up in Jupyter
#include <string>
#include "../poisson_multigrid.h"

namespace py = pybind11;

using PMG = poisson_multigrid<double>;

PYBIND11_MODULE(poisson_multigrid, m) {
  m.doc() = "pybind11 bindings for the multigrid Poisson solver in poisson_multigrid.h";

  // Equivalent of SWIG's  %template(poisson_multigrid_double) poisson_multigrid<double>;
  py::class_<PMG>(m, "poisson_multigrid_double")
    // Constructor. rho must cover the full grid *including* the boundary,
    // i.e. shape (L+2, L+2). (The C++ constructor would silently resize a
    // smaller array, shifting the source by one cell, so we check here.)
    .def(py::init([](const PMG::matrix_type& rho, double accuracy, int L, int n_smooth) {
           if (rho.size() != static_cast<size_t>(L + 2) ||
               rho[0].size() != static_cast<size_t>(L + 2))
             throw py::value_error("rho must have shape (L+2, L+2) = (" +
                                   std::to_string(L + 2) + ", " + std::to_string(L + 2) + ")");
           // Multigrid coarsening L -> L/2 (each coarse point = 2x2 block of fine points)
           // needs L to be a power of 2 (2, 4, 8, 16, ...)
           if (L < 1 || (L & (L - 1)) != 0)
             throw py::value_error("L must be a power of 2 (e.g. 16, 32, 64, ...)");
           return new PMG(rho, accuracy, L, n_smooth);
         }),
         py::arg("rho"), py::arg("accuracy") = 0.001,
         py::arg("L") = 64, py::arg("n_smooth") = 5)

    // execute() may print progress with std::cout; route it into the notebook
    .def("execute", &PMG::execute,
         py::call_guard<py::scoped_ostream_redirect>())

    // One multigrid cycle (the body of the loop in execute()).
    // Returns the relative change in psi during this cycle.
    .def("v_cycle", [](PMG& p) {
           p.reset_psi();
           p.two_grid(p.get_h(), p.get_psi(), p.get_rho());
           p.inc_steps();
           return p.relative_error();
         })

    // n plain Gauss-Seidel sweeps on the fine grid, no multigrid (for comparison)
    .def("smooth", [](PMG& p, int n) {
           for (int k = 0; k < n; ++k)
             p.Gauss_Seidel(p.get_h(), p.get_psi(), p.get_rho());
         }, py::arg("n") = 1)

    .def("reset_psi", &PMG::reset_psi)
    .def("relative_error", &PMG::relative_error)

    // The getters are overloaded (const / non-const), so use lambdas.
    // Each returns a *copy* as a list of lists -> wrap with np.array().
    .def("get_psi",     [](const PMG& p) { return p.get_psi(); })
    .def("get_psi_new", [](const PMG& p) { return p.get_psi_new(); })
    .def("get_rho",     [](const PMG& p) { return p.get_rho(); })

    .def("set_psi",     &PMG::set_psi,     py::arg("i"), py::arg("j"), py::arg("f"))
    .def("set_psi_new", &PMG::set_psi_new, py::arg("i"), py::arg("j"), py::arg("f"))
    .def("set_rho",     &PMG::set_rho,     py::arg("i"), py::arg("j"), py::arg("f"))

    .def("get_h",     &PMG::get_h)
    .def("get_steps", &PMG::get_steps);
}
