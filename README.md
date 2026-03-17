# TRM (Transport-Reaction Model)

Numerický model pro simulaci transportně-reakčních procesů využívající propojení knihoven PhreeqcRM a Armadillo.

## Struktura projektu

### Zdrojové soubory
* **trm_main.cpp**: Vstupní bod aplikace, správa argumentů a základní inicializace adresářů.
* **trm.cpp / trm.h**: Hlavní řídicí logika simulace (třída `trm_main`).
* **trm_trans.cpp / trm_trans.h**: Implementace transportních algoritmů.
* **trm_react.cpp / trm_react.h**: Rozhraní pro chemické reakce využívající PhreeqcRM.
* **trm_inout.cpp / trm_inout.h**: Modul pro vstupně-výstupní operace.
* **tinyxml2.cpp / tinyxml2.h**: Knihovna pro zpracování konfiguračních XML souborů.

### Datové soubory
* **inputs/**: Obsahuje PHREEQC databáze (`phreeqc.dat`) a definice okrajových/počátečních podmínek (`.phr`, `.csv`).
* **TRMexample.xml**: Výchozí konfigurační soubor simulace.

## Požadavky a závislosti

Sestavení vyžaduje CMake (min. 2.8) a následující knihovny:
* **PhreeqcRM** (v3.6.2-15100).
* **Armadillo** (v10.2.1).
* **BLAS / LAPACK**.

*Poznámka: Cesty k těmto knihovnám jsou v `CMakeLists.txt` aktuálně definovány absolutně pro prostředí Windows (C:/Trmkl/...). Pro kompilaci v jiném prostředí je nutná úprava těchto proměnných.*.

## Instrukce pro sestavení

1. Vytvořte sestavovací adresář:
   ```bash
   mkdir build
   cd build
