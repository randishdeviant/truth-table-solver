#include <algorithm>
#include <cctype>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// Konfigurasi debug
constexpr bool DEBUG = false;

// --- DEFINISI STRUKTUR DATA & ENUM ---

enum class JenisToken { VAR, NOT, AND, OR, IMP, IFF, LPAREN, RPAREN };

struct Token {
  JenisToken jenis;
  std::string teks;
  size_t posisi;
};

enum class JenisNode { VAR, NOT, AND, OR, IMP, IFF };

struct Node {
  JenisNode jenis;
  char var_name;
  int kiri;
  int kanan;
};

struct AST {
  std::vector<Node> nodes;
  int akar;
};

struct SubExprInfo {
  int node_idx;
  std::string teks;
};

// --- TAHAP 1: INPUT READER ---
std::string bacaInput() {
  std::cout << "Masukkan ekspresi logika (gunakan spasi untuk setiap token): ";
  std::string baris;
  if (!std::getline(std::cin, baris)) {
    throw std::runtime_error("Error (input): gagal membaca input.");
  }
  size_t start = baris.find_first_not_of(" \t\r\n");
  if (start == std::string::npos) {
    throw std::runtime_error("Error (input): input kosong.");
  }
  size_t end = baris.find_last_not_of(" \t\r\n");
  return baris.substr(start, end - start + 1);
}

// --- TAHAP 2: LEXER ---
std::vector<Token> lexer(const std::string &input) {
  std::vector<Token> tokens;
  std::stringstream ss(input);
  std::string kata;
  size_t posisi = 0;

  while (ss >> kata) {
    posisi++;
    if (kata == "NOT") {
      tokens.push_back({JenisToken::NOT, kata, posisi});
    } else if (kata == "AND") {
      tokens.push_back({JenisToken::AND, kata, posisi});
    } else if (kata == "OR") {
      tokens.push_back({JenisToken::OR, kata, posisi});
    } else if (kata == "IMP") {
      tokens.push_back({JenisToken::IMP, kata, posisi});
    } else if (kata == "IFF") {
      tokens.push_back({JenisToken::IFF, kata, posisi});
    } else if (kata == "(") {
      tokens.push_back({JenisToken::LPAREN, kata, posisi});
    } else if (kata == ")") {
      tokens.push_back({JenisToken::RPAREN, kata, posisi});
    } else if (kata.length() == 1 && kata[0] >= 'A' && kata[0] <= 'Z') {
      tokens.push_back({JenisToken::VAR, kata, posisi});
    } else {
      throw std::runtime_error("Error (lexer): token tidak dikenal \"" + kata +
                               "\" pada posisi " + std::to_string(posisi) +
                               ".");
    }
  }

  if (tokens.empty()) {
    throw std::runtime_error("Error (lexer): input kosong.");
  }
  return tokens;
}

// --- TAHAP 3: PARSER (Recursive Descent) ---
struct ParserContext {
  std::vector<Token> tokens;
  size_t pos = 0;
  std::vector<Node> nodes;

  int tambahNode(JenisNode j, char v = '\0', int k = -1, int kan = -1) {
    nodes.push_back({j, v, k, kan});
    return static_cast<int>(nodes.size()) - 1;
  }
};

int parseExpr(ParserContext &ctx);
int parseIff(ParserContext &ctx);
int parseImp(ParserContext &ctx);
int parseOr(ParserContext &ctx);
int parseAnd(ParserContext &ctx);
int parseNot(ParserContext &ctx);
int parsePrimary(ParserContext &ctx);

int parseExpr(ParserContext &ctx) { return parseIff(ctx); }

int parseIff(ParserContext &ctx) {
  int left = parseImp(ctx);
  while (ctx.pos < ctx.tokens.size() &&
         ctx.tokens[ctx.pos].jenis == JenisToken::IFF) {
    ctx.pos++;
    int right = parseImp(ctx);
    left = ctx.tambahNode(JenisNode::IFF, '\0', left, right);
  }
  return left;
}

int parseImp(ParserContext &ctx) {
  int left = parseOr(ctx);
  if (ctx.pos < ctx.tokens.size() &&
      ctx.tokens[ctx.pos].jenis == JenisToken::IMP) {
    ctx.pos++;
    int right = parseImp(ctx);
    left = ctx.tambahNode(JenisNode::IMP, '\0', left, right);
  }
  return left;
}

int parseOr(ParserContext &ctx) {
  int left = parseAnd(ctx);
  while (ctx.pos < ctx.tokens.size() &&
         ctx.tokens[ctx.pos].jenis == JenisToken::OR) {
    ctx.pos++;
    int right = parseAnd(ctx);
    left = ctx.tambahNode(JenisNode::OR, '\0', left, right);
  }
  return left;
}

int parseAnd(ParserContext &ctx) {
  int left = parseNot(ctx);
  while (ctx.pos < ctx.tokens.size() &&
         ctx.tokens[ctx.pos].jenis == JenisToken::AND) {
    ctx.pos++;
    int right = parseNot(ctx);
    left = ctx.tambahNode(JenisNode::AND, '\0', left, right);
  }
  return left;
}

int parseNot(ParserContext &ctx) {
  if (ctx.pos < ctx.tokens.size() &&
      ctx.tokens[ctx.pos].jenis == JenisToken::NOT) {
    ctx.pos++;
    int right = parseNot(ctx);
    return ctx.tambahNode(JenisNode::NOT, '\0', right, -1);
  }
  return parsePrimary(ctx);
}

int parsePrimary(ParserContext &ctx) {
  if (ctx.pos >= ctx.tokens.size()) {
    throw std::runtime_error("Error (parser): ekspresi tidak lengkap atau "
                             "operator kehilangan operand kanan.");
  }
  Token t = ctx.tokens[ctx.pos];
  if (t.jenis == JenisToken::VAR) {
    ctx.pos++;
    return ctx.tambahNode(JenisNode::VAR, t.teks[0], -1, -1);
  } else if (t.jenis == JenisToken::LPAREN) {
    ctx.pos++;
    int node = parseExpr(ctx);
    if (ctx.pos >= ctx.tokens.size() ||
        ctx.tokens[ctx.pos].jenis != JenisToken::RPAREN) {
      throw std::runtime_error(
          "Error (parser): kurung buka tanpa pasangan kurung tutup.");
    }
    ctx.pos++;
    return node;
  } else if (t.jenis == JenisToken::AND || t.jenis == JenisToken::OR ||
             t.jenis == JenisToken::IMP || t.jenis == JenisToken::IFF) {
    throw std::runtime_error("Error (parser): operator " + t.teks +
                             " di posisi salah.");
  } else {
    throw std::runtime_error("Error (parser): primary tidak valid.");
  }
}

AST parser(const std::vector<Token> &tokens) {
  ParserContext ctx;
  ctx.tokens = tokens;
  int akar = parseExpr(ctx);
  if (ctx.pos < ctx.tokens.size()) {
    throw std::runtime_error(
        "Error (parser): token berlebih setelah ekspresi selesai (\"" +
        ctx.tokens[ctx.pos].teks + "\").");
  }
  return {ctx.nodes, akar};
}

// --- TAHAP 4: PENGUMPUL VARIABEL & SUB-EKSPRESI ---
void dfsVar(const AST &ast, int idx, std::vector<char> &vars) {
  if (idx == -1)
    return;
  const Node &n = ast.nodes[idx];
  if (n.jenis == JenisNode::VAR) {
    if (std::find(vars.begin(), vars.end(), n.var_name) == vars.end()) {
      vars.push_back(n.var_name);
    }
  } else {
    dfsVar(ast, n.kiri, vars);
    dfsVar(ast, n.kanan, vars);
  }
}

std::vector<char> kumpulkanVariabel(const AST &ast) {
  std::vector<char> vars;
  dfsVar(ast, ast.akar, vars);
  if (vars.size() > 3) {
    throw std::runtime_error("Error (variabel): ditemukan " +
                             std::to_string(vars.size()) +
                             " variabel unik; maksimal 3.");
  }
  return vars;
}

std::string buildNodeString(const AST &ast, int idx) {
  if (idx == -1)
    return "";
  const Node &n = ast.nodes[idx];
  if (n.jenis == JenisNode::VAR) {
    return std::string(1, n.var_name);
  } else if (n.jenis == JenisNode::NOT) {
    return "NOT " + buildNodeString(ast, n.kiri);
  } else {
    std::string op;
    if (n.jenis == JenisNode::AND)
      op = "AND";
    else if (n.jenis == JenisNode::OR)
      op = "OR";
    else if (n.jenis == JenisNode::IMP)
      op = "IMP";
    else if (n.jenis == JenisNode::IFF)
      op = "IFF";
    return "(" + buildNodeString(ast, n.kiri) + " " + op + " " +
           buildNodeString(ast, n.kanan) + ")";
  }
}

void collectNodesPostOrder(const AST &ast, int idx, std::vector<int> &indices) {
  if (idx == -1)
    return;
  const Node &n = ast.nodes[idx];
  collectNodesPostOrder(ast, n.kiri, indices);
  collectNodesPostOrder(ast, n.kanan, indices);
  if (n.jenis != JenisNode::VAR) {
    indices.push_back(idx);
  }
}

int getPrecedence(JenisNode jenis) {
  switch (jenis) {
  case JenisNode::NOT:
    return 5; // Terkuat
  case JenisNode::AND:
    return 4;
  case JenisNode::OR:
    return 3;
  case JenisNode::IMP:
    return 2;
  case JenisNode::IFF:
    return 1; // Terlemah
  case JenisNode::VAR:
    return 0;
  }
  return 0;
}

std::vector<SubExprInfo> kumpulkanSubEkspresi(const AST &ast) {
  std::vector<int> raw_indices;
  collectNodesPostOrder(ast, ast.akar, raw_indices);

  std::vector<SubExprInfo> subs;
  std::vector<std::string> seen;

  for (int idx : raw_indices) {
    if (idx == ast.akar)
      continue; // Akar dicetak di bagian akhir
    std::string s = buildNodeString(ast, idx);
    if (std::find(seen.begin(), seen.end(), s) == seen.end()) {
      seen.push_back(s);
      subs.push_back({idx, s});
    }
  }

  // Urutkan dari prioritas operator terkuat ke terlemah (NOT > AND > OR > IMP >
  // IFF)
  std::sort(subs.begin(), subs.end(),
            [&](const SubExprInfo &a, const SubExprInfo &b) {
              int precA = getPrecedence(ast.nodes[a.node_idx].jenis);
              int precB = getPrecedence(ast.nodes[b.node_idx].jenis);
              if (precA != precB) {
                return precA > precB; // Kekuatan lebih tinggi di depan
              }
              return a.teks.length() <
                     b.teks.length(); // Jika sama, yang lebih pendek di depan
            });

  return subs;
}

// --- TAHAP 5: GENERATOR KOMBINASI ---
std::vector<std::vector<bool>> generateKombinasi(size_t jumlahVar) {
  std::vector<std::vector<bool>> hasil;
  if (jumlahVar == 0)
    return hasil;
  size_t totalBaris = 1 << jumlahVar;
  for (size_t i = 0; i < totalBaris; ++i) {
    std::vector<bool> baris(jumlahVar);
    for (size_t j = 0; j < jumlahVar; ++j) {
      baris[j] = (i >> (jumlahVar - 1 - j)) & 1;
    }
    hasil.push_back(baris);
  }
  return hasil;
}

// --- TAHAP 6: EVALUATOR ---
bool evaluator(const AST &ast, int idx, const std::map<char, bool> &nilaiVar) {
  if (idx == -1)
    return false;
  const Node &n = ast.nodes[idx];
  switch (n.jenis) {
  case JenisNode::VAR:
    return nilaiVar.at(n.var_name);
  case JenisNode::NOT:
    return !evaluator(ast, n.kiri, nilaiVar);
  case JenisNode::AND:
    return evaluator(ast, n.kiri, nilaiVar) &&
           evaluator(ast, n.kanan, nilaiVar);
  case JenisNode::OR:
    return evaluator(ast, n.kiri, nilaiVar) ||
           evaluator(ast, n.kanan, nilaiVar);
  case JenisNode::IMP:
    return !evaluator(ast, n.kiri, nilaiVar) ||
           evaluator(ast, n.kanan, nilaiVar);
  case JenisNode::IFF:
    return evaluator(ast, n.kiri, nilaiVar) ==
           evaluator(ast, n.kanan, nilaiVar);
  }
  return false;
}

// --- TAHAP 7: PRINTER DENGAN PERATAAN KOLOM ---
void cetakTabel(const std::vector<char> &vars,
                const std::vector<std::vector<bool>> &kombos, const AST &ast,
                const std::string &ekspresiAsli) {
  std::vector<SubExprInfo> subExprs = kumpulkanSubEkspresi(ast);

  // Kumpulkan seluruh header kolom
  std::vector<std::string> headers;
  for (char v : vars)
    headers.push_back(std::string(1, v));
  for (const auto &sub : subExprs)
    headers.push_back(sub.teks);

  // Hitung lebar kolom berdasarkan panjang header agar rata rapi
  std::vector<size_t> lebarKolom(headers.size());
  for (size_t i = 0; i < headers.size(); ++i) {
    lebarKolom[i] = headers[i].length();
  }

  // Evaluasi seluruh baris data terlebih dahulu untuk menentukan lebar jika
  // diperlukan (Dalam kasus T/F, panjang nilai selalu 1 karakter, jadi lebar
  // minimal dipegang oleh header)

  // Cetak Header
  for (size_t i = 0; i < headers.size(); ++i) {
    std::cout << headers[i];
    if (i + 1 < headers.size()) {
      std::cout << " ";
    }
  }
  std::cout << " | " << ekspresiAsli << "\n";

  // Cetak Baris Data
  for (const auto &kombo : kombos) {
    std::map<char, bool> nilaiVar;
    size_t colIdx = 0;

    // Cetak Variabel
    for (size_t i = 0; i < vars.size(); ++i) {
      nilaiVar[vars[i]] = kombo[i];
      std::string valStr = kombo[i] ? "T" : "F";
      // Rata tengah/kanan sesuai lebar header
      int padding = static_cast<int>(lebarKolom[colIdx]) - 1;
      if (padding > 0)
        std::cout << std::string(padding, ' ');
      std::cout << valStr << " ";
      colIdx++;
    }

    // Cetak Sub-Ekspresi (diurutkan dari terkuat ke terlemah)
    for (const auto &sub : subExprs) {
      bool val = evaluator(ast, sub.node_idx, nilaiVar);
      std::string valStr = val ? "T" : "F";
      int padding = static_cast<int>(lebarKolom[colIdx]) - 1;
      if (padding > 0)
        std::cout << std::string(padding, ' ');
      std::cout << valStr << " ";
      colIdx++;
    }

    // Cetak Hasil Akhir di sebelah kanan |
    bool hasilAkhir = evaluator(ast, ast.akar, nilaiVar);
    std::cout << "| " << (hasilAkhir ? "T" : "F") << "\n";
  }
}

void cetakSambutan() {
  std::cout << "=============================\n"
            << "     TRUTH TABLE SOLVER      \n"
            << "=============================\n"
            << "\n"
            << "FITUR\n"
            << " - Variabel huruf A sampai Z.\n"
            << " - Operator NOT (Negasi ~).\n"
            << " - Operator AND (Konjungsi ∧).\n"
            << " - Operator OR  (Disjungsi ∨).\n"
            << " - Operator IMP (Implikasi ⇒).\n"
            << " - Operator IFF (Biimplikasi ⇔).\n"
            << " - Tanda kurung () untuk mengelompokkan sub ekspresi.\n"
            << "KETENTUAN\n"
            << " - Notasi ekspresi ditulis seperti ini \"A AND B\" atau \"( A "
               "AND B ) OR NOT C\".\n"
            << "  - Harus huruf kapital, setiap token dipisah oleh spasi.\n"
            << "  - Misal ekspresi logika \"(p ∧ q) ∨ (~q ∧ r)\" jika ditulis "
               "dalam notasi program ini maka menjadi \"( P AND Q ) OR ( NOT Q "
               "AND R )\".\n\n";
}

// --- ORKESTRASI MAIN ---
int main() {
  try {
    cetakSambutan();
    std::string inputMentah = bacaInput();
    std::vector<Token> tokens = lexer(inputMentah);
    AST ast = parser(tokens);
    std::vector<char> variabel = kumpulkanVariabel(ast);
    std::vector<std::vector<bool>> kombinasi =
        generateKombinasi(variabel.size());
    cetakTabel(variabel, kombinasi, ast, inputMentah);
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
  return 0;
}
