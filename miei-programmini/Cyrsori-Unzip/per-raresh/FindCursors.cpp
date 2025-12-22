#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <regex>
#include <windows.h>
#include <fstream>

namespace fs = std::filesystem;

// Estrae ZIP usando 7zip se disponibile, altrimenti PowerShell
bool estraZip(const fs::path& zipPath, const fs::path& destPath) {
    try {
        fs::create_directories(destPath);
        
        // Prova prima con 7zip (più veloce e affidabile)
        std::string cmd7z = "7z x \"" + zipPath.string() + "\" -o\"" + destPath.string() + "\" -y >nul 2>&1";
        if (system(cmd7z.c_str()) == 0) {
            std::cout << "Estratto con 7zip." << std::endl;
            return true;
        }
        
        // Fallback a tar (incluso in Windows 10+)
        std::string cmdTar = "tar -xf \"" + zipPath.string() + "\" -C \"" + destPath.string() + "\" 2>nul";
        if (system(cmdTar.c_str()) == 0) {
            std::cout << "Estratto con tar." << std::endl;
            return true;
        }
        
        // Ultimo tentativo con PowerShell (sincrono)
        std::cout << "Uso PowerShell (potrebbe richiedere tempo)..." << std::endl;
        std::string cmdPS = "powershell -NoProfile -Command \"& {Add-Type -A 'System.IO.Compression.FileSystem'; [IO.Compression.ZipFile]::ExtractToDirectory('" + 
                           zipPath.string() + "', '" + destPath.string() + "')}\" 2>nul";
        
        int result = system(cmdPS.c_str());
        return result == 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Eccezione: " << e.what() << std::endl;
        return false;
    }
}

// Cerca ricorsivamente una cartella
fs::path trovaCursorDir(const fs::path& root, const std::string& nomePersonaggio = "") {
    try {
        for (const auto& entry : fs::recursive_directory_iterator(root)) {
            if (entry.is_directory()) {
                std::string nome = entry.path().filename().string();
                std::string nomeLower = nome;
                std::transform(nomeLower.begin(), nomeLower.end(), nomeLower.begin(), ::tolower);
                
                // Cerca "Cursors" case-insensitive
                if (nomeLower == "cursors" || nomeLower == "cursor") {
                    std::cout << "Trovata cartella: " << entry.path() << std::endl;
                    return entry.path();
                }
                
                // Cerca anche "NomePersonaggio Cursors" (es: "EllenJoe Cursors")
                if (!nomePersonaggio.empty()) {
                    std::string expectedName = nomePersonaggio + " cursors";
                    std::string expectedNameLower = expectedName;
                    std::transform(expectedNameLower.begin(), expectedNameLower.end(), 
                                 expectedNameLower.begin(), ::tolower);
                    
                    if (nomeLower == expectedNameLower) {
                        std::cout << "Trovata cartella: " << entry.path() << std::endl;
                        return entry.path();
                    }
                }
            }
        }
    } catch (...) {}
    return fs::path();
}

// Estrae il nome del personaggio dal nome del file
std::string estraiNomePersonaggio(const std::string& nomeFile) {
    // Pattern migliorato per gestire vari formati
    std::vector<std::regex> patterns = {
        std::regex(R"(Windows\s*(.+?)\s*-\s*BLZ\.zip)", std::regex::icase),
        std::regex(R"(Trial\s+Version\s*(.+?)\s*-\s*BLZ\.zip)", std::regex::icase),
        std::regex(R"((.+?)\s+Cursors\.zip)", std::regex::icase),  // Nuovo pattern per "Nome Cursors.zip"
        std::regex(R"((.+?)Cursors\.zip)", std::regex::icase),     // Nuovo pattern per "NomeCursors.zip" (senza spazio)
        std::regex(R"((.+?)\s*-\s*BLZ\.zip)", std::regex::icase)
    };
    
    for (const auto& pattern : patterns) {
        std::smatch match;
        if (std::regex_search(nomeFile, match, pattern) && match.size() > 1) {
            std::string nome = match[1].str();
            nome.erase(0, nome.find_first_not_of(" \t"));
            nome.erase(nome.find_last_not_of(" \t") + 1);
            if (!nome.empty()) return nome;
        }
    }
    
    return "Unknown";
}

// Sposta ricorsivamente i contenuti
bool spostaContenuti(const fs::path& src, const fs::path& dest) {
    try {
        std::cout << "Creazione cartella destinazione..." << std::endl;
        fs::create_directories(dest);
        int count = 0;
        
        std::cout << "Scansione file da " << src << "..." << std::endl;
        
        for (const auto& entry : fs::recursive_directory_iterator(src)) {
            if (entry.is_regular_file()) {
                fs::path relativePath = fs::relative(entry.path(), src);
                fs::path destPath = dest / relativePath;
                
                std::cout << "  Copia: " << relativePath.string() << std::flush;
                
                fs::create_directories(destPath.parent_path());
                fs::copy(entry.path(), destPath, fs::copy_options::overwrite_existing);
                count++;
                
                std::cout << " OK" << std::endl;
            }
        }
        
        std::cout << "Totale: " << count << " file copiati." << std::endl;
        return count > 0;
    } catch (const std::exception& e) {
        std::cerr << "\nErrore: " << e.what() << std::endl;
        return false;
    }
}

int main() {
    std::cout << "=== BLZ Cursor Organizer v2 ===" << std::endl << std::endl;
    
    fs::path downloads = "C:\\Users\\Rares Fazio\\Downloads";
    std::vector<fs::path> filesBLZ;
    
    // Cerca file BLZ.zip e Cursors.zip
    std::cout << "Ricerca file cursori (BLZ.zip e Cursors.zip)..." << std::endl;
    
    try {
        for (const auto& entry : fs::directory_iterator(downloads)) {
            if (entry.is_regular_file()) {
                std::string filename = entry.path().filename().string();
                std::string lower = filename;
                std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
                
                // Cerca sia "blz.zip" che "cursors.zip"
                if (lower.find("blz.zip") != std::string::npos || 
                    lower.find("cursors.zip") != std::string::npos) {
                    filesBLZ.push_back(entry.path());
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Errore: " << e.what() << std::endl;
        return 1;
    }
    
    if (filesBLZ.empty()) {
        std::cout << "Nessun file BLZ.zip trovato." << std::endl;
        std::cout << "Premi Invio per uscire...";
        std::cin.get();
        return 0;
    }
    
    std::cout << "Trovati " << filesBLZ.size() << " file:" << std::endl;
    for (size_t i = 0; i < filesBLZ.size(); i++) {
        std::cout << "  [" << (i+1) << "] " << filesBLZ[i].filename().string() << std::endl;
    }
    
    // Chiedi destinazione una volta sola
    std::cout << "\nVuoi specificare una cartella personalizzata? (s/n): ";
    std::string risposta;
    std::getline(std::cin, risposta);
    
    fs::path destinazioneBase;
    if (risposta == "s" || risposta == "S") {
        std::cout << "Inserisci il percorso: ";
        std::string pathCustom;
        std::getline(std::cin, pathCustom);
        destinazioneBase = fs::path(pathCustom);
    } else {
        destinazioneBase = fs::path("D:/OneDrive/Desktop/Cursori");
    }
    
    // Crea la cartella base se non esiste
    try {
        fs::create_directories(destinazioneBase);
    } catch (const std::exception& e) {
        std::cerr << "ERRORE: impossibile creare " << destinazioneBase << std::endl;
        std::cerr << "Dettagli: " << e.what() << std::endl;
        std::cout << "Premi Invio per uscire...";
        std::cin.get();
        return 1;
    }
    
    std::cout << "\nDestinazione: " << destinazioneBase.string() << std::endl << std::endl;
    
    // Processa ogni file
    int successi = 0;
    for (const auto& zipFile : filesBLZ) {
        std::cout << "--- [" << zipFile.filename().string() << "] ---" << std::endl;
        
        std::string nomePersonaggio = estraiNomePersonaggio(zipFile.filename().string());
        std::cout << "Personaggio: " << nomePersonaggio << std::endl;
        
        fs::path tempDir = downloads / ("_temp_" + nomePersonaggio + "_" + std::to_string(GetTickCount()));
        
        std::cout << "Estrazione..." << std::endl;
        if (!estraZip(zipFile, tempDir)) {
            std::cerr << "ERRORE nell'estrazione!" << std::endl;
            std::cout << "Premi Invio per continuare...";
            std::cin.get();
            continue;
        }
        
        // Cerca ricorsivamente la cartella Cursors
        fs::path cursorsDir = trovaCursorDir(tempDir, nomePersonaggio);
        fs::path sourceDir;
        
        if (cursorsDir.empty()) {
            std::cout << "Cartella 'Cursors' non trovata, controllo file cursori nella root..." << std::endl;
            
            // Conta file cursore nella root
            int cursorFiles = 0;
            for (const auto& entry : fs::directory_iterator(tempDir)) {
                if (entry.is_regular_file()) {
                    std::string ext = entry.path().extension().string();
                    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
                    if (ext == ".cur" || ext == ".ani" || ext == ".inf") {
                        cursorFiles++;
                    }
                }
            }
            
            if (cursorFiles > 0) {
                std::cout << "Trovati " << cursorFiles << " file cursore, uso la root." << std::endl;
                sourceDir = tempDir;
            } else {
                std::cerr << "Nessun file cursore trovato!" << std::endl;
                std::cout << "Contenuto estratto:" << std::endl;
                for (const auto& e : fs::directory_iterator(tempDir)) {
                    std::cout << "  " << e.path().filename().string() << std::endl;
                }
                std::cout << "Premi Invio per saltare questo file...";
                std::cin.get();
                fs::remove_all(tempDir);
                continue;
            }
        } else {
            sourceDir = cursorsDir;
        }
        
        // Sposta i file
        fs::path destinazioneFinale = destinazioneBase / nomePersonaggio;
        std::cout << "Destinazione finale: " << destinazioneFinale.string() << std::endl;
        
        // Verifica che la destinazione sia valida
        if (destinazioneFinale.string().length() > 200) {
            std::cerr << "ERRORE: Percorso troppo lungo!" << std::endl;
            fs::remove_all(tempDir);
            continue;
        }
        
        std::cout << "Inizio copia file..." << std::endl;
        
        if (!spostaContenuti(sourceDir, destinazioneFinale)) {
            std::cerr << "Errore nello spostamento!" << std::endl;
            fs::remove_all(tempDir);
            continue;
        }
        
        // Pulizia
        std::cout << "Pulizia..." << std::endl;
        try {
            fs::remove_all(tempDir);
            fs::remove(zipFile);
            std::cout << "OK!" << std::endl;
            successi++;
        } catch (const std::exception& e) {
            std::cerr << "Errore pulizia: " << e.what() << std::endl;
        }
        
        std::cout << std::endl;
    }
    
    std::cout << "=== Completato: " << successi << "/" << filesBLZ.size() << " ===" << std::endl;
    std::cout << "Premi Invio per uscire...";
    std::cin.get();
    
    return 0;
}