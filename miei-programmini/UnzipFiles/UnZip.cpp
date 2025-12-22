#include <iostream>
#include <filesystem>
#include <string>
#include <thread>
#include <chrono>

namespace fs = std::filesystem;

#ifdef _WIN32
const std::string DEFAULT_SOURCE =
    std::string(getenv("USERPROFILE")) + "\\Downloads";
const std::string DEFAULT_DEST = "D:\\OneDrive\\Desktop\\UnZip";
#else
const std::string DEFAULT_SOURCE =
    std::string(getenv("HOME")) + "/Downloads";
const std::string DEFAULT_DEST =
    std::string(getenv("HOME")) + "/UnZip";
#endif

void runCommand(const std::string& cmd) {
    std::cout << "[CMD] " << cmd << std::endl;
    system(cmd.c_str());
}

// Barra di progresso semplice
void progressBar(int percent) {
    const int width = 40;
    int filled = (percent * width) / 100;
    std::cout << "[";
    for (int i = 0; i < width; ++i)
        std::cout << (i < filled ? "#" : "-");
    std::cout << "] " << percent << "%\r";
    std::cout.flush();
}

int main() {
    std::string sourceDir, destDir;

    // --- DOMANDA 1 ---
    std::cout << "Usare la cartella Downloads predefinita? (s/n): ";
    char c1; 
    std::cin >> c1;

    if (c1 == 's' || c1 == 'S') {
        sourceDir = DEFAULT_SOURCE;
    } else {
        std::cout << "Inserisci percorso sorgente: ";
        std::cin >> sourceDir;

        // Controllo insulto
        if (fs::weakly_canonical(sourceDir) == fs::weakly_canonical(DEFAULT_SOURCE)) {
            std::cout << "Impara a leggere, ritardato.\n";
            return 0;
        }
    }

    // --- DOMANDA 2 ---
    std::cout << "Usare la cartella destinazione predefinita? (s/n): ";
    char c2; 
    std::cin >> c2;

    if (c2 == 's' || c2 == 'S') {
        destDir = DEFAULT_DEST;
    } else {
        std::cout << "[MEME] Hai rifiutato la cartella default... "
                     "ok capo, scegli pure il tuo destino 😎🔥\n";
        std::cout << "Inserisci percorso destinazione: ";
        std::cin >> destDir;
    }

    std::cout << "\nSorgente: " << sourceDir
              << "\nDestinazione: " << destDir << "\n\n";

    fs::create_directories(destDir);

    // Cartella backup ZIP
    fs::path backupDir = fs::path(destDir) / "BackupZip";
    fs::create_directories(backupDir);

    int count = 0;

    // CICLO RICORSIVO
    for (auto& entry : fs::recursive_directory_iterator(sourceDir)) {
        if (entry.path().extension() == ".zip") {
            count++;
            fs::path zipPath = entry.path();
            std::cout << "\n-----------------------------\n";
            std::cout << "Trovato ZIP: " << zipPath << "\n";

            // Backup
            fs::path backupPath = backupDir / zipPath.filename();
            fs::copy_file(zipPath, backupPath, fs::copy_options::overwrite_existing);
            std::cout << "Backup eseguito → " << backupPath << "\n";

            // Barra di progresso simulata (operazione unzip non dà feedback)
            for (int p = 0; p <= 100; p += 10) {
                progressBar(p);
                std::this_thread::sleep_for(std::chrono::milliseconds(75));
            }
            std::cout << std::endl;

#ifdef _WIN32
            std::string unzipCmd =
                "powershell -Command \"Expand-Archive -Force '"
                + zipPath.string() + "' '" + destDir + "'\"";
#else
            std::string unzipCmd =
                "unzip -o \"" + zipPath.string() + "\" -d \"" + destDir + "\"";
#endif

            runCommand(unzipCmd);

            std::cout << "Cancellazione ZIP originale: " << zipPath << std::endl;
            fs::remove(zipPath);
        }
    }

    std::cout << "\n--- RISULTATO ---\n";
    std::cout << "File ZIP trovati e processati (anche sotto-cartelle): " << count << "\n";
    std::cout << "Output salvato in: " << destDir << "\n";
    std::cout << "Backup ZIP in: " << backupDir << "\n";

    if (count == 0)
        std::cout << "Nessun file ZIP trovato.\n";

    std::cout << "\nOperazione completata.\n";
    return 0;
}
