# AETHER 3.0 Hardware Monitor

AETHER is a real-time hardware monitoring application for Windows that I developed using C++ and Qt. It allows you to monitor your CPU, GPU, RAM, storage and network performance, with live graphs and a modern interface. It currently supports both Intel and AMD processors, but only NVIDIA graphics cards.

I'm still learning programming, and I created this project with the help of OpenAI Codex to improve my skills and learn more about software development. AETHER is a personal project that I plan to keep improving over time.

Any feedback, suggestions or bug reports are welcome!

Applicazione Windows in C++20 e Qt 6.12.1. Dashboard, CPU, GPU, RAM, Storage,
Network e Settings usano componenti grafici condivisi, grafici storici di 60
secondi e una barra laterale compatta opzionale. La Dashboard usa cinque
pannelli adattivi con indicatori circolari per CPU e GPU. La palette usa nero
profondo con accenti azzurri e viola.
I grafici scorrono in modo continuo e raccordano i campioni senza modificare
le letture dei sensori. Indicatori circolari e barre animano i cambi di valore;
"Riduci le animazioni" disattiva queste transizioni.
Il pulsante `?` accanto al titolo della Dashboard apre una guida sempre
disponibile alle metriche, ai grafici e al significato di `N/A`; segue la lingua
selezionata nelle impostazioni.

## Compilazione e avvio

Da PowerShell, nella cartella del progetto:

```powershell
& 'C:/Qt/Tools/CMake_64/bin/cmake.exe' -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Debug `
  -DCMAKE_PREFIX_PATH='C:/Qt/6.12.1/mingw_64' `
  -DCMAKE_MAKE_PROGRAM='C:/Qt/Tools/Ninja/ninja.exe' `
  -DCMAKE_CXX_COMPILER='C:/Qt/Tools/mingw1510_64/bin/g++.exe'
& 'C:/Qt/Tools/CMake_64/bin/cmake.exe' --build build --config Debug
.\build\AETHER.exe
```

La cartella `build` presente su questo PC contiene già le librerie Qt distribuite
con `windeployqt`. Dopo una build nuova o su un'altra macchina, eseguire
`& 'C:/Qt/6.12.1/mingw_64/bin/windeployqt.exe' build/AETHER.exe` per includere i
runtime necessari. VS Code usa `build`, come indicato in `.vscode/settings.json`.
Le traduzioni compilate sono in `build/i18n` e devono accompagnare
l'eseguibile se lo si sposta.

Il test rapido verifica navigazione, campionamento delle pagine, impostazioni,
cinque lingue e apertura della guida. Usa soltanto la propria configurazione in
`build/smoke_settings`.

Da PowerShell:

```powershell
& 'C:/Qt/Tools/CMake_64/bin/ctest.exe' --test-dir build --output-on-failure
```

## Struttura

- `src/pages`: pagine Dashboard, CPU, GPU, RAM, Storage, Network e Settings.
- `src/ui/widgets` e `src/ui/windows`: componenti condivisi e finestra principale.
- `src/i18n` e `translations`: caricamento e cataloghi delle cinque lingue.
- `src/tests/page_smoke.cpp`: test rapido dell'applicazione.
- `build`: output CMake e runtime Qt; è escluso da Git.

## Origine dei dati e limiti

Capacità e traffico sono mostrati in unità decimali: 1 KB = 1.000 byte,
1 MB = 1.000.000 byte, 1 GB = 1.000.000.000 byte e 1 TB = 1.000.000.000.000
byte. I valori MiB restituiti da NVIDIA-SMI sono convertiti in byte prima della
formattazione. Le percentuali continuano a usare i contatori originali.
La card "Total RAM" mostra invece la capacità nominale dei moduli installati,
letta con `GetPhysicallyInstalledSystemMemory`: su questo PC i due moduli da
8 GB vengono indicati come 16 GB. RAM usata e disponibile restano in unità
decimali; la percentuale usa i byte di memoria indirizzabili forniti da Windows.

- GPU: `nvidia-smi` viene eseguito in modo asincrono. La pagina e la Dashboard
  mostrano la prima GPU NVIDIA. Un campo non supportato appare come `N/A`.
- CPU: Windows fornisce utilizzo e frequenza corrente; il valore `MaxMhz` viene
  etichettato come riferimento di base, non come frequenza turbo garantita.
  Temperatura e potenza CPU restano `N/A` senza un sensore affidabile.
- RAM: `GlobalMemoryStatusEx` e `GetPerformanceInfo` di Windows.
- Storage: volumi montati di Qt; tipo e contatori I/O tramite API Windows quando
  disponibili. Se il driver non espone i contatori, l'attività appare `N/A`.
- Network: IP di Qt e contatori a 64 bit di Windows. Le schede attive sono
  sommate nei riquadri principali; con VPN o schede virtuali lo stesso traffico
  può comparire in più interfacce. Ogni scheda mostra anche i propri contatori.
- Settings: l'opzione di avvio con Windows è disattivata finché l'utente non la
  seleziona. La voce di avvio punta al percorso corrente dell'eseguibile: dopo
  uno spostamento occorre impostarla di nuovo.
- Interfaccia: English è la lingua iniziale; Italiano, Français, Deutsch ed
  Español sono selezionabili in Settings. QTranslator carica i file `.qm`
  generati da CMake. Le descrizioni delle metriche sono disattivabili.
- Grafici: la cronologia resta di 60 secondi; griglia, bordo e marcatore del
  primo campione indicano chiaramente dove inizia la traccia raccolta.
- RAM: i valori di memoria impegnata, limite e carico Windows restano disponibili
  nella sezione espandibile "Dettagli avanzati".

Le copie di backup e gli output di compilazione non fanno parte del repository.
