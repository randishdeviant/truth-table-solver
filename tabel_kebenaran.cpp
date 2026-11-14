#include <iostream>
#include <string>

std::string bacaInput() {
  std::string input;
  std::cout << "Masukkan ekspresi: ";
  std::getline(std::cin, input);

  return input;
}

int main() {
  std::cout << "==== PENYELESAI TABEL KEBENARAN ====\n";
  std::string inputDiterima = bacaInput();
  std::cout << "Input yang diterima <" << inputDiterima << ">";
}
