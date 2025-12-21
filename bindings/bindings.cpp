#include <pybind11/pybind11.h>
#include "../OrderBook.hpp"

namespace py = pybind11;

PYBIND11_MODULE(lob_engine, m) {
    m.doc() = "High-Performance Limit Order Book Plugin";

    py::class_<OrderBook>(m, "OrderBook")
        .def(py::init<>()) // Bind the constructor
        .def("add_order", &OrderBook::add_order, 
             "Add a limit order",
             py::arg("id"), py::arg("price"), py::arg("qty"), py::arg("is_bid"))
        .def("cancel_order", &OrderBook::cancel_order, "Cancel an order by ID")
        .def("match_order", &OrderBook::match_order, "Execute a market order")
        .def("print_book", &OrderBook::print_book, "Print the book to stdout")
        .def("print_statement", &OrderBook::print_statement, "Print the book statement to stdout")
        .def("get_best_bid", &OrderBook::get_best_bid, "Get best bid {price, qty}")
        .def("get_best_ask", &OrderBook::get_best_ask, "Get best ask {price, qty}");
}