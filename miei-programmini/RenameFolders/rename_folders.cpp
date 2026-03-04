#include <iostream>
#include <filesystem>
#include <regex>
#include <string_view>

namespace fs = std::filesystem;

int main() {
    std::string path;
    std::cout << "Inserisci il path della cartella da rinominare: ";
    std::getline(std::cin, path);

    if (!fs::exists(path) || !fs::is_directory(path)) {
        std::cerr << "Errore: il percorso non esiste o non è una cartella.\n";
        return 1;
    }

    // Pattern: dd-mm-yyyy + resto
    static const std::regex pattern(R"(^(\d{2})-(\d{2})-(\d{4})(.*)$)");

    for (const auto& entry : fs::directory_iterator(path)) {
        if (!entry.is_directory())
            continue;

        const std::string name = entry.path().filename().string();

        // Ottimizzazione: se il nome è troppo corto per contenere una data, saltalo
        if (name.size() < 10)
            continue;

        std::smatch match;
        if (!std::regex_match(name, match, pattern))
            continue;

        // Estrazioni già direct indexing, senza copie inutili
        std::string_view giorno = match[1].str();
        std::string_view mese   = match[2].str();
        std::string_view anno   = match[3].str();
        std::string_view resto  = match[4].str();

        std::string nuovo_nome;
        nuovo_nome.reserve(name.size()); // ottimizzazione memoria
        nuovo_nome.append(anno).append("-")
                  .append(mese).append("-")
                  .append(giorno)
                  .append(resto);

        if (nuovo_nome == name)
            continue; // nessun cambiamento necessario

        fs::path nuovo_path = entry.path().parent_path() / nuovo_nome;
        std::error_code ec;

        fs::rename(entry.path(), nuovo_path, ec);

        if (ec) {
            std::cerr << "Errore nel rinominare '" << name
                      << "' → '" << nuovo_nome << "': "
                      << ec.message() << "\n";
        } else {
            std::cout << "Rinominato: " << name
                      << " → " << nuovo_nome << "\n";
        }
    }

    std::cout << "Operazione completata.\n";
    
    return 0;
}
