#include <pybind11/pybind11.h>
#include <pybind11/stl.h>       // automatic std::vector <-> python list / numpy array conversion
#include <pybind11/iostream.h>  // redirect std::cout so C++ output shows up in Jupyter
#include "../poisson_mg.h"

namespace py = pybind11;

using PMG = poisson_mg<double>;

PYBIND11_MODULE(poisson_mg, m) {
  m.doc() = "pybind11 bindings for the multigrid Poisson solver in poisson_mg.h";

  // Equivalent of SWIG's  %template(poisson_mg_double) poisson_mg<double>;
  py::class_<PMG>(m, "poisson_mg_double")
    .def(py::init<const PMG::matrix_type&, double, int, int>(),
         py::arg("rho"), py::arg("accuracy") = 0.001,
         py::arg("L") = 64, py::arg("n_smooth") = 5)

    // execute() prints progress with std::cout; route it into the notebook
    .def("execute", &PMG::execute,
         py::call_guard<py::scoped_ostream_redirect>())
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
