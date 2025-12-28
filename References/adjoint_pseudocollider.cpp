// adjoint_pseudocollider.cpp
// Minimal adjoint "pseudo-collider" for neutron elastic scattering (isotropic in CM)
// Demonstrates one adjoint collision step: E_parent = E_child / xi, weight *= xi^{-3/2} (scalar flux convention)
// Author: RMC Chat Assistant
// Build:   g++ -O2 -std=c++17 adjoint_pseudocollider.cpp -o adjoint_pseudocollider
// Example: ./adjoint_pseudocollider -n 5 -E 0.5 -A 12.0 -mode scalar_flux -seed 1
//
// Notes:
//  - This example focuses on energy mapping + weight update only (no direction kinematics shown).
//  - 'scalar_flux' mode uses nonrelativistic v ~ sqrt(E), giving weight factor xi^{-3/2}.
//  - 'no_velocity' mode ignores velocity ratio, using only the Jacobian 1/xi.
//  - The xi distribution is uniform in [alpha, 1], with alpha = ((A-1)/(A+1))^2, for elastic neutron-nucleus scattering
//    isotropic in the center-of-mass frame and target at rest.

#include <iostream>
#include <iomanip>
#include <random>
#include <string>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <stdexcept>

struct AdjointState {
    double E;   // "child" energy E' (post-collision in forward picture), eV
    double w;   // history weight
    double A;   // target mass number (e.g., 12 for Carbon)
};

enum class ConserveMode { ScalarFlux, NoVelocity };

double alpha_from_A(double A) {
    // alpha = ((A-1)/(A+1))^2
    double num = (A - 1.0);
    double den = (A + 1.0);
    if (den == 0.0) throw std::runtime_error("Invalid A for alpha computation (A = -1).");
    double r = num / den;
    return r * r;
}

double sample_xi(std::mt19937_64& rng, double A) {
    double a = alpha_from_A(A);
    if (a < 0.0 || a > 1.0) throw std::runtime_error("alpha out of [0,1] (check A).");
    std::uniform_real_distribution<double> U(0.0, 1.0);
    return a + (1.0 - a) * U(rng);
}

struct StepResult {
    double xi;
    double weight_factor;
};

StepResult adjoint_elastic_step(AdjointState& st, ConserveMode mode, std::mt19937_64& rng) {
    // Child known: E' = st.E
    double Ep = st.E;
    if (Ep <= 0.0) throw std::runtime_error("Child energy E' must be > 0.");
    double xi = sample_xi(rng, st.A);
    if (xi <= 0.0) throw std::runtime_error("Sampled xi <= 0 (should not happen).");

    double E_parent = Ep / xi;
    double w_factor = 1.0;

    switch (mode) {
        case ConserveMode::ScalarFlux:
            // v_parent/v_child = sqrt(E_parent/Ep) = sqrt(1/xi)
            // Jacobian dE_parent/dEp = 1/xi
            // => weight *= (1/xi) * sqrt(1/xi) = xi^{-3/2}
            w_factor = std::pow(xi, -1.5);
            break;
        case ConserveMode::NoVelocity:
            // Ignore velocity ratio; keep only Jacobian
            w_factor = 1.0 / xi;
            break;
    }

    st.E = E_parent;
    st.w *= w_factor;

    return {xi, w_factor};
}

void print_usage(const char* prog) {
    std::cerr << "Usage: " << prog << " [options]\n"
              << "  -n <int>         Number of demo trials (default 5)\n"
              << "  -E <float>       Detected child energy E' in eV (default 0.5)\n"
              << "  -A <float>       Target mass number (default 12.0)\n"
              << "  -mode <m>        'scalar_flux' (default) or 'no_velocity'\n"
              << "  -seed <uint64>   RNG seed (default 1)\n"
              << "  -h               Show this help\n";
}

int main(int argc, char** argv) {
    int n = 5;
    double E_detected = 0.5;
    double A = 12.0;
    ConserveMode mode = ConserveMode::ScalarFlux;
    std::uint64_t seed = 1;

    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "-n") == 0 && i+1 < argc) {
            n = std::stoi(argv[++i]);
        } else if (std::strcmp(argv[i], "-E") == 0 && i+1 < argc) {
            E_detected = std::stod(argv[++i]);
        } else if (std::strcmp(argv[i], "-A") == 0 && i+1 < argc) {
            A = std::stod(argv[++i]);
        } else if (std::strcmp(argv[i], "-mode") == 0 && i+1 < argc) {
            std::string m = argv[++i];
            if (m == "scalar_flux") mode = ConserveMode::ScalarFlux;
            else if (m == "no_velocity") mode = ConserveMode::NoVelocity;
            else {
                std::cerr << "Unknown mode: " << m << "\n";
                print_usage(argv[0]);
                return 1;
            }
        } else if (std::strcmp(argv[i], "-seed") == 0 && i+1 < argc) {
            seed = static_cast<std::uint64_t>(std::stoull(argv[++i]));
        } else if (std::strcmp(argv[i], "-h") == 0 || std::strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown/invalid option: " << argv[i] << "\n";
            print_usage(argv[0]);
            return 1;
        }
    }

    try {
        std::mt19937_64 rng(seed);
        std::cout << std::fixed << std::setprecision(6);
        std::cout << "--- Démo collision adjointe (neutron élastique) ---\n";
        std::cout << "Entrée : E' = " << E_detected << " eV, w = 1, A = " << A
                  << ", mode = " << (mode == ConserveMode::ScalarFlux ? "scalar_flux" : "no_velocity") << "\n";

        for (int i = 0; i < n; ++i) {
            AdjointState st{E_detected, 1.0, A};
            auto res = adjoint_elastic_step(st, mode, rng);
            std::cout << "[" << (i+1) << "] xi=" << res.xi
                      << " -> E_parent=" << st.E << " eV"
                      << ", facteur poids=" << res.weight_factor
                      << ", w=" << st.w << "\n";
        }

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
