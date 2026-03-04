#include <iostream>
#include <vector>

int ricercaBinaria(const std::vector<int>& arr, int target) {
    int inizio = 0;
    int fine = arr.size() - 1;

    while (inizio <= fine) {
        // Calcolo del punto medio ottimizzato
        int medio = inizio + (fine - inizio) / 2;

        if (arr[medio] == target) {
            return medio; // Trovato! Ritorna l'indice
        }

        if (arr[medio] < target) {
            inizio = medio + 1; // Cerca nella metà destra
        } else {
            fine = medio - 1;   // Cerca nella metà sinistra
        }
    }

    return -1; // Non trovato
}

int main() {
    std::vector<int> numeri = {2, 5, 8, 12, 16, 23, 38, 56, 72, 91};
    int target = 23;
    
    int risultato = ricercaBinaria(numeri, target);
    
    if (risultato != -1)
        std::cout << "Elemento trovato all'indice: " << risultato << std::endl;
    else
        std::cout << "Elemento non trovato." << std::endl;

    return 0;
}