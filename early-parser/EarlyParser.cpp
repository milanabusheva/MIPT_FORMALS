#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <fstream>


class GrammarError : public std::exception {
public:
  GrammarError(const std::string& message, const std::string& filename) : message("GRAMMAR_ERROR: " + message + " called by test in " + filename + "\n") {}

  const char* what() const noexcept override
    {
        return message.c_str();
    }

private:
  std::string message;
};

class InputStringError : public std::exception {
  public:
  InputStringError(const std::string& message, const std::string& filename) : message("INPUT_STRING_ERROR: " + message + " called by test in " + filename + "\n") {}
  
    const char* what() const noexcept override
      {
          return message.c_str();
      }
  
  private:
    std::string message;
  };

class Grammar {
 private:
  char start;
  std::string nonterminals;
  std::string terminals;
  std::vector<std::pair<char, std::string>> rules;

  std::vector<std::string> strings_for_check;

  static bool is_nonterminal(char c) {
    return c >= 'A' && c <= 'Z';
  }

  static bool is_terminal(char c) {
    static const std::string extra_symbols = "()[]{}+-*/%^";
    if (c >= 'a' && c <= 'z') {
      return true;
    }
    if (c >= '0' && c <= '9') {
      return true;
    }

    return extra_symbols.contains(c);
  }

  static bool is_only_nonterminals(std::string& s) {
    for (char c : s) {
      if (!is_nonterminal(c)) {
        return false;
      }
    }
    return true;
  }

  static bool is_only_terminals(std::string& s) {
    for (char c : s) {
      if (!is_terminal(c)) {
        return false;
      }
    }
    return true;
  }

  static bool is_string_from_alphabet(std::string& s) {
    for (char c : s) {
      if (!is_terminal(c) && !is_nonterminal(c)) {
        return false;
      }
    }
    return true;
  }

  std::pair<char, std::string> process_rule(const std::string& line, const std::string& filename, std::string rule_number) const {
    // обрабатываем корректность правила, возвращая левую и правую части
    int cur_pos = 0;
    std::cout << line << std::endl;
    if (cur_pos == line.size()) {
      throw GrammarError("Incorrect format of rule " + rule_number, filename);
    }

    // получаем левую часть, которая в нашей грамматике обязана состоять из 1 нетерминала
    char non_terminal = line[cur_pos++];
    if (!nonterminals.contains(non_terminal)) {
      throw GrammarError("Incorrect format of rule " + rule_number, filename);
    }

    // скип пробельных симолов
    while (cur_pos < line.size() && isspace(line[cur_pos])) {
      ++cur_pos;
    }

    // проверка что дальше ->
    if (cur_pos + 1 >= line.size()) {
      throw GrammarError("Incorrect format of rule " + rule_number, filename);
    }

    if (line[cur_pos] != '-' || line[cur_pos + 1] != '>') {
      throw GrammarError("Incorrect format of rule " + rule_number, filename);
    }

    cur_pos += 2;
    
    // скип пробельных симолов
    while (cur_pos < line.size() && isspace(line[cur_pos])) {
      ++cur_pos;
    }

    // epsilon правило
    if  (line.size() == cur_pos) {
      return {non_terminal, ""};
    }

    std::string right_part = line.substr(cur_pos, line.size() - cur_pos);
    
    // правая часть состоит из любых нетерминалов/терминалов
    if (!is_string_from_alphabet(right_part)) {
      throw GrammarError("Incorrect format of rule " + rule_number, filename);
    }

    return {non_terminal, right_part};
  }

  void process_grammar(std::ifstream& in, const std::string& filename) {
    // читаем грамматику
    int n, t, p;
    in >> n >> t >> p;

    // обрабатываем корректность данных множеств нетерминалов и терминалов
    in >> nonterminals;
    if (n != nonterminals.size() || !is_only_nonterminals(nonterminals)) {
      throw GrammarError("Incorrect format of input non-terminals", filename);
    }

    in >> terminals;
    if (t != terminals.size() || !is_only_terminals(terminals)) {
      throw GrammarError("Incorrect format of input terminals", filename);
    }
    // заполняем правила
    rules.resize(p);
    std::string line;
    
    // getline требует
    in.ignore(1, '\n');
    
    for (int i = 0; i < p; ++i) {
      if (!std::getline(in , line)) {
        throw GrammarError("Incorrect number of rules", filename);
      }
      std::cout << line << std::endl;
      rules[i] = process_rule(line, filename, std::to_string(i + 1));
    }

    // получаем стартовый нетерминал
    if (!std::getline(in, line) || line.size() != 1 || !is_nonterminal(line[0])) {
      throw GrammarError("Incorrect start non-terminal", filename);
    }

    start = line[0];
  }

  void save_check_strings(std::ifstream& in, const std::string& filename) {
    // читаем и сохраняем данные на проверку строки
    int m;
    if (!(in >> m)) {
      throw InputStringError("No number of strings to check", filename);
    }
    if (m <= 0 || m > 100000) {
      throw InputStringError("Number strings to check doesn't belong to the range 1...100000", filename);

    }
    strings_for_check.resize(m);

    std::string line;
    // проверяем все строки, что они состоят только из терминалов
    for (int i = 0; i < m; ++i) {
      if (!std::getline(in, line)) {
        throw InputStringError("Incorrect number of strings to check", filename);
      }

      if (!is_only_terminals(line)) {
        throw InputStringError("Strings must include only terminals, but string " + std::to_string(i + 1) + "include other symbols", filename);
      }

      strings_for_check[i] = line;
    }
  }

 public:
  Grammar(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
      throw GrammarError("Can't open file of test", filename);
    }
    
    process_grammar(in, filename);
    save_check_strings(in, filename);

    if (!in.eof()) {
      throw InputStringError("File contain extra information after correct input", filename);
    }
  }

  std::string get_nonterminals() const noexcept {
    return nonterminals;
  }

  std::string get_terminals() const noexcept {
    return terminals;
  }


};

class Early : Grammar {
public:
  static Early fit(const Grammar& g) {
    return Early(g);
  }

  Early(const Grammar& g) : Grammar(g) {}

  bool predict(std::string& s) {
    return false;
  }
};

int main() {
  Grammar g("input.txt");
  std::cout << "OK\n";
}
