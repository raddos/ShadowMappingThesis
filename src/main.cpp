// @Raddos copyright
//
// Ulazna tacka programa. Namerno je ovde sto manje logike - sve bitno
// zivi u core::Application, a main samo hvata izuzetke da se program
// ne bi "tiho" srusio bez ikakve poruke u konzoli.

#include "core/Application.h"

#include <iostream>
#include <exception>

int main() {
    try {
        core::Application app;
        app.Run();
    } catch (const std::exception& e) {
        // Ako pukne inicijalizacija (GLFW, GLAD, sejder koji se ne kompajlira...)
        // bar zelim da vidim zasto, umesto da se prozor samo zatvori.
        std::cerr << "Fatalna greska: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
