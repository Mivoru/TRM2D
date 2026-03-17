TRM (Transport-Reaction Model)
Projekt TRM je nástroj pro simulaci transportně-reakčních procesů, využívající knihovny PhreeqcRM pro geochemické výpočty a Armadillo pro lineární algebru.

Obsah repozitáře
Projekt je rozdělen do logických modulů:

Hlavní logika:

trm_main.cpp: Vstupní bod programu. Zajišťuje parsování argumentů příkazové řádky, inicializaci výpočetního jádra a sekvenci výpočtu.

trm.cpp / trm.h: Hlavní řídicí třída trm_main, která koordinuje načítání vstupů, běh simulace a ukládání výsledků.

Moduly simulace:

trm_trans.cpp / trm_trans.h: Implementace transportní části modelu.

trm_react.cpp / trm_react.h: Implementace reakční části modelu s využitím PhreeqcRM.

trm_module.cpp / trm_module.h: Obecné definice pro moduly.

Vstupy a výstupy:

trm_inout.cpp / trm_inout.h: Správa čtení a zápisu dat.

tinyxml2.cpp / tinyxml2.h: Knihovna pro parsování XML konfiguračních souborů.

Data a konfigurace:

inputs/: Adresář obsahující PHREEQC databáze (phreeqc.dat), okrajové podmínky (bc_*.phr) a iniciační soubory.

TRMexample.xml: Ukázkový konfigurační soubor simulace.

Požadavky a závislosti
Pro úspěšnou kompilaci jsou vyžadovány následující komponenty (cesty jsou v CMakeLists.txt nastaveny napevno pro vývojové prostředí):

CMake (verze 2.8 nebo vyšší).

PhreeqcRM: Knihovna pro reakční transport.

Armadillo: Knihovna pro lineární algebru.

BLAS/LAPACK: Podkladové knihovny pro numerické výpočty (např. OpenBLAS nebo MKL).

Poznámka: Aktuální CMakeLists.txt obsahuje absolutní cesty k závislostem na disku C:/Trmkl/.... Před kompilací na jiném stroji je nutné tyto cesty upravit nebo nahradit standardním voláním find_package()..

Kompilace
Projekt využívá sestavovací systém CMake.

Vytvořte build adresář: mkdir build && cd build

Generujte konfigurační soubory: cmake ..

Sestavte projekt: cmake --build . (nebo použijte Visual Studio s otevřením složky jako CMake projektu).

Výstupem je binární soubor trm (nebo trm.exe).

Spuštění a používání
Program se spouští z příkazové řádky s jedním volitelným argumentem – cestou k XML konfiguračnímu souboru.

Bash
./trm cesta/k/vasemu_nastaveni.xml
Pokud argument není zadán, program se pokusí načíst výchozí soubor TRMexample.xml.

Při spuštění se automaticky vytvářejí složky log/ a results/ pro ukládání výstupů.

Struktura výstupů
Po proběhnutí simulace naleznete data v těchto umístěních:

log/: Logovací soubory o průběhu výpočtu.

results/transport/: Mezivýsledky transportní části.

results/reaction/: Výsledky geochemických reakcí.

Orientace v kódu
Konfigurace: Začněte v trm_main.cpp, kde uvidíte, jak se inicializuje objekt trm_main.

Řízení výpočtu: Metoda calculate() v trm.cpp obsahuje hlavní časovou smyčku, která střídavě volá transportní a reakční krok.

Fyzikální model: Detaily transportních rovnic hledejte v trm_trans.cpp. Chemické interakce a propojení s PHREEQC jsou v trm_react.cpp.
