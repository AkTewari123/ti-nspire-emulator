#include <iostream>
#include <functional>
#include <cmath>
#include <iomanip>
#include <string>
#include <stdexcept>

// ──────────────────────────────────────────────
//  Integration Methods
// ──────────────────────────────────────────────

// Riemann (midpoint) sum
double riemann(std::function<double(double)> f, double a, double b, int n) {
    double h = (b - a) / n;
    double sum = 0.0;
    for (int i = 0; i < n; ++i)
        sum += f(a + (i + 0.5) * h);
    return sum * h;
}

// Trapezoidal rule
double trapezoidal(std::function<double(double)> f, double a, double b, int n) {
    double h = (b - a) / n;
    double sum = 0.5 * (f(a) + f(b));
    for (int i = 1; i < n; ++i)
        sum += f(a + i * h);
    return sum * h;
}

// Simpson's 1/3 rule  (n must be even)
double simpsons(std::function<double(double)> f, double a, double b, int n) {
    if (n % 2 != 0) ++n;          // silently enforce even
    double h = (b - a) / n;
    double sum = f(a) + f(b);
    for (int i = 1; i < n; ++i)
        sum += f(a + i * h) * (i % 2 == 0 ? 2.0 : 4.0);
    return sum * h / 3.0;
}

// Gaussian quadrature (5-point Gauss–Legendre)
double gaussian(std::function<double(double)> f, double a, double b, int n) {
    // 5-point nodes and weights on [-1, 1]
    static const double nodes[5] = {
        -0.9061798459, -0.5384693101, 0.0,
         0.5384693101,  0.9061798459
    };
    static const double weights[5] = {
        0.2369268851, 0.4786286705, 0.5688888889,
        0.4786286705, 0.2369268851
    };

    double mid = 0.5 * (a + b);
    double half = 0.5 * (b - a);
    double result = 0.0;
    for (int i = 0; i < 5; ++i)
        result += weights[i] * f(mid + half * nodes[i]);
    return half * result;
}

// Adaptive Simpson's (recursive, with tolerance)
double adaptive_simpsons(std::function<double(double)> f,
                         double a, double b,
                         double tol, int depth = 0) {
    double c    = (a + b) / 2.0;
    double h    = b - a;
    double fa   = f(a), fb = f(b), fc = f(c);
    double S    = (h / 6.0) * (fa + 4*fc + fb);
    double left = (h / 12.0) * (fa + 4*f((a+c)/2.0) + fc);
    double right= (h / 12.0) * (fc + 4*f((c+b)/2.0) + fb);
    double delta= left + right - S;
    if (depth >= 50 || std::abs(delta) <= 15.0 * tol)
        return left + right + delta / 15.0;
    return adaptive_simpsons(f, a, c, tol/2.0, depth+1)
         + adaptive_simpsons(f, c, b, tol/2.0, depth+1);
}

// ──────────────────────────────────────────────
//  Built-in test functions
// ──────────────────────────────────────────────

std::function<double(double)> get_function(int choice) {
    switch (choice) {
        case 1: return [](double x){ return x * x; };                        // x²
        case 2: return [](double x){ return std::sin(x); };                  // sin(x)
        case 3: return [](double x){ return std::exp(x); };                  // eˣ
        case 4: return [](double x){ return 1.0 / x; };                      // 1/x
        case 5: return [](double x){ return std::sqrt(x); };                 // √x
        case 6: return [](double x){ return x*x*x - 3*x*x + 2*x - 1; };    // x³-3x²+2x-1
        case 7: return [](double x){ return std::cos(x) * std::exp(-x); };  // cos(x)e^(-x)
        default: throw std::invalid_argument("Invalid function choice.");
    }
}

std::string function_name(int choice) {
    switch (choice) {
        case 1: return "f(x) = x²";
        case 2: return "f(x) = sin(x)";
        case 3: return "f(x) = eˣ";
        case 4: return "f(x) = 1/x";
        case 5: return "f(x) = √x";
        case 6: return "f(x) = x³ - 3x² + 2x - 1";
        case 7: return "f(x) = cos(x)·e^(-x)";
        default: return "unknown";
    }
}

// ──────────────────────────────────────────────
//  Main
// ──────────────────────────────────────────────

int main() {
    std::cout << std::fixed << std::setprecision(10);
    std::cout << "╔══════════════════════════════════════╗\n";
    std::cout << "║    C++ Numerical Integrator  v1.0    ║\n";
    std::cout << "╚══════════════════════════════════════╝\n\n";

    // --- Select function ---
    std::cout << "Select a function to integrate:\n";
    std::cout << "  1. f(x) = x²\n";
    std::cout << "  2. f(x) = sin(x)\n";
    std::cout << "  3. f(x) = eˣ\n";
    std::cout << "  4. f(x) = 1/x\n";
    std::cout << "  5. f(x) = √x\n";
    std::cout << "  6. f(x) = x³ - 3x² + 2x - 1\n";
    std::cout << "  7. f(x) = cos(x)·e^(-x)\n";
    std::cout << "Choice: ";
    int fchoice;
    std::cin >> fchoice;

    std::function<double(double)> f;
    try { f = get_function(fchoice); }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    // --- Bounds ---
    double a, b;
    std::cout << "\nEnter lower bound a: ";
    std::cin >> a;
    std::cout << "Enter upper bound b: ";
    std::cin >> b;
    if (a >= b) {
        std::cerr << "Error: a must be less than b.\n";
        return 1;
    }

    // --- Number of subintervals ---
    int n;
    std::cout << "Enter number of subintervals n (e.g. 1000): ";
    std::cin >> n;
    if (n <= 0) { std::cerr << "Error: n must be positive.\n"; return 1; }

    // --- Method selection ---
    std::cout << "\nSelect integration method:\n";
    std::cout << "  1. Riemann (midpoint)\n";
    std::cout << "  2. Trapezoidal rule\n";
    std::cout << "  3. Simpson's 1/3 rule\n";
    std::cout << "  4. Gaussian quadrature (5-point)\n";
    std::cout << "  5. Adaptive Simpson's\n";
    std::cout << "  6. All methods (compare)\n";
    std::cout << "Choice: ";
    int mchoice;
    std::cin >> mchoice;

    std::cout << "\n──────────────────────────────────────────\n";
    std::cout << "Integrating " << function_name(fchoice)
              << " from " << a << " to " << b << "\n";
    std::cout << "──────────────────────────────────────────\n";

    auto print_result = [](const std::string& name, double val) {
        std::cout << std::left << std::setw(28) << name
                  << "= " << val << "\n";
    };

    switch (mchoice) {
        case 1: print_result("Riemann (n=" + std::to_string(n) + ")",
                             riemann(f, a, b, n)); break;
        case 2: print_result("Trapezoidal (n=" + std::to_string(n) + ")",
                             trapezoidal(f, a, b, n)); break;
        case 3: print_result("Simpson's (n=" + std::to_string(n) + ")",
                             simpsons(f, a, b, n)); break;
        case 4: print_result("Gaussian (5-pt)",
                             gaussian(f, a, b, n)); break;
        case 5: print_result("Adaptive Simpson's",
                             adaptive_simpsons(f, a, b, 1e-10)); break;
        case 6:
            print_result("Riemann (n=" + std::to_string(n) + ")",
                         riemann(f, a, b, n));
            print_result("Trapezoidal (n=" + std::to_string(n) + ")",
                         trapezoidal(f, a, b, n));
            print_result("Simpson's (n=" + std::to_string(n) + ")",
                         simpsons(f, a, b, n));
            print_result("Gaussian (5-pt)",
                         gaussian(f, a, b, n));
            print_result("Adaptive Simpson's",
                         adaptive_simpsons(f, a, b, 1e-10));
            break;
        default:
            std::cerr << "Invalid method choice.\n"; return 1;
    }

    std::cout << "──────────────────────────────────────────\n";
    return 0;
}