# PRVS Kernel

**PRVS Kernel** ist ein eigenständiges, in C entwickeltes Kernelprojekt für x86-64/AMD64. Es ist kein Linux-Kernel und baut nicht auf Linux auf. Das Projekt entwickelt seine Startsequenz, architekturspezifischen Kernelteile und Treiber-Anbindung selbst. Der aktuelle Schwerpunkt liegt auf einer schlanken, leistungsorientierten Struktur und dem gezielten Einsatz architekturspezifischer Implementierungen dort, wo sie sinnvoll sind.

> **Projektstatus:** Das Repository befindet sich in aktiver Entwicklung. Die vorhandene Build-Konfiguration zielt auf AMD64/x86-64; eine allgemeine Unterstützung weiterer Architekturen oder ein vollständiges Betriebssystem mit allen üblichen Anwenderfunktionen ist daraus nicht abzuleiten.

## Leitgedanken und Architektur

### Architekturabhängiger Einstiegspunkt

PRVS Kernel verfolgt bewusst nicht das Muster eines einzigen, architekturunabhängigen Kernel-Einstiegspunkts, der anschließend alle Plattformdetails über mehrere generische Abstraktionsschichten vermittelt. Stattdessen liegt der eigentliche Start- und Initialisierungspfad unter `src/arch/<architektur>/`. Für die aktuelle Zielarchitektur ist das `src/arch/amd64/`.

Der architekturspezifische Kernel übernimmt damit die Verantwortung für CPU- und Plattformdetails und bindet die gemeinsam verwendbaren Kernelmodule gezielt ein. Architekturunabhängiger Code muss folglich keinen künstlichen universellen Einstiegspunkt darstellen. Diese Aufteilung soll unnötige Abstraktionskosten vermeiden und ermöglicht dort direkte, optimierbare Implementierungen, wo sie für Leistung oder Hardwarezugriff erforderlich sind.

### Gemeinsam nutzbarer Code auf derselben Ebene wie `arch`

Verzeichnisse auf derselben Ebene wie `src/arch` sind für gemeinsam verwendbare Komponenten vorgesehen. Dazu gehören – entsprechend der Build-Konfiguration – insbesondere `kernel`, `std`, `drivers` und `hal`. Diese Module sollen nicht selbst an eine bestimmte CPU-Architektur gebunden sein. Die Architekturimplementierung verwendet beziehungsweise initialisiert sie, und Treiber greifen für architekturabhängige Kernel-Dienste auf definierte Schnittstellen zurück.

„Architekturunabhängig“ bedeutet dabei eine Entwurfsgrenze, nicht die Behauptung, dass jeder vorhandene Code bereits auf jeder Architektur ausführbar wäre. Die tatsächlich unterstützte Architektur ergibt sich aus den verfügbaren Implementierungen und dem Build-System; derzeit ist dies AMD64.

### STDDI – Standard Driver Interface

Das **Standard Driver Interface (STDDI)** stellt Treibern gemeinsame Kernel-Dienste über architekturunabhängige Funktionsdeklarationen bereit. Die Schnittstelle ist in `src/include/drivers/stddi/stddi.h` beschrieben. Ein Treiber kann beispielsweise `_stddi_panic()` aufrufen, ohne die konkrete architekturspezifische Panic-Implementierung selbst kennen zu müssen.

Das Header-Interface umfasst derzeit unter anderem:

- Kernel-Panic und Debug-Ausgabe,
- Prüffunktionen für 8- und 16-Bit-Prüfsummen,
- Abfragen und Verwaltung gesperrter Speicherbereiche,
- Page-, Global-Tiny-Slab- und Cache-Allokation sowie die passenden Freigabefunktionen.

Die Schnittstelle ist projektintern und in Entwicklung. Allokations- und Freigabefunktionen müssen paarweise entsprechend ihrer dokumentierten Verwendung eingesetzt werden (z. B. `_stddi_pgalloc()` mit `_stddi_pgfree()`). STDDI ist kein extern standardisiertes ABI und sollte als Kernel-API dieses Projekts verstanden werden.

### Prinzipien im Überblick

- **Eigener Kernel:** keine Linux-Kernelbasis und keine Linux-spezifische Architektur des Projekts.
- **Explizite Architekturgrenze:** Start, Initialisierung und hardwarenahe Implementierungen liegen unter `src/arch/<architektur>/`.
- **Gemeinsame Komponenten daneben:** gemeinsam verwendbare Kernel-, Standard-, Treiber- und HAL-Module liegen außerhalb von `src/arch`.
- **Treiber über STDDI:** Treiber sollen gemeinsame Kernel-Funktionen über eine einheitliche Schnittstelle ansprechen, statt interne architekturspezifische Details unnötig zu duplizieren.
- **Leistung durch gezielte Direktheit:** Abstraktion wird nicht als Selbstzweck eingeführt; architekturspezifischer Code darf Hardware- und CPU-Eigenschaften direkt nutzen.
- **Freestanding-Umgebung:** der Kernel wird ohne normale Benutzerraum-Laufzeit und ohne Standard-Startdateien gelinkt.

## Repository-Aufbau

```text
.
├── Makefile                 # Build-, ISO-, QEMU- und PXE-Ziele
├── src/
│   ├── arch/amd64/          # AMD64-spezifischer Kernel, Init, HAL und Treiber
│   ├── drivers/             # Gemeinsam organisierte Treiberkomponenten
│   ├── hal/                 # Hardware-Abstraktionskomponenten
│   ├── kernel/              # Allgemeine Kernelkomponenten
│   ├── std/                 # Kernelinterne Standard-/Hilfsfunktionen
│   └── include/             # Öffentliche Header, nach Bereichen strukturiert
├── ldscripts/amd64.ld       # Linkerskript für AMD64
├── limine/                  # Limine-Bootloader-Dateien und Hilfsdateien
├── iso/                     # ISO-Eingabedateien und Limine-Konfiguration
├── build/                   # Generierte Objektdateien und Kernel-Artefakte
└── os.iso                   # Erzeugtes bootfähiges ISO-Abbild
```

Die konkrete Belegung einzelner Unterverzeichnisse kann sich während der Entwicklung ändern. Die Architekturunabhängigkeit ist insbesondere ein Organisations- und Schnittstellenprinzip; maßgeblich sind die tatsächlich vorhandenen Implementierungen.

## Voraussetzungen

Für den regulären Build werden benötigt:

- GNU Make,
- Clang (als C-Compiler und Linker-Treiber),
- NASM,
- `objcopy` für gegebenenfalls eingebundene Raw-Assemblerdateien,
- `xorriso` zum Erstellen des ISO-Abbilds,
- die im Repository erwarteten Limine-Dateien unter `limine/` (unter anderem die BIOS-/UEFI-Bootdateien).

Für den optionalen QEMU-Lauf werden zusätzlich `qemu-system-x86_64`, eine passende KVM-Unterstützung und eine OVMF-Firmware benötigt. Das aktuelle `run`-Ziel enthält eine **lokale, fest eingetragene OVMF-Datei** (`/home/danielh/Downloads/OVMF_CODE.fd`) und ist daher nicht ohne Anpassung auf anderen Rechnern portabel.

## Bauen

Kernel-ELF erzeugen:

```sh
make kernel
```

Das Ergebnis liegt unter `build/kernel.elf`.

Bootfähiges ISO erzeugen:

```sh
make iso
```

Oder als Standardziel (entspricht aktuell dem ISO-Build):

```sh
make
```

Das erzeugte Abbild heißt `os.iso`. Die Makefile-Regel erstellt die ISO-Eingabestruktur unter `iso/` neu und kopiert Kernel und Limine-Dateien hinein. Änderungen an dieser generierten Struktur können dabei überschrieben werden.

Die Architektur kann formal über `ARCH` gewählt werden, beispielsweise:

```sh
make kernel ARCH=amd64
```

Das Vorhandensein dieser Variablen bedeutet nicht, dass andere Architekturen bereits unterstützt werden: Compiler-Flags, Linkerskript und Boot-Erzeugung sind derzeit auf AMD64/x86-64 ausgelegt.

### Relevante Build-Einstellungen

Die Makefile-Konfiguration nutzt unter anderem:

- `-ffreestanding` und Linken ohne Standardbibliothek beziehungsweise Standard-Startdateien,
- `ldscripts/amd64.ld` als Linkerskript,
- `-march=x86-64-v3` als Compiler-Ziel,
- deaktivierte SIMD-/FPU-Codegenerierung in den angegebenen Compiler-Flags,
- Limine für das Laden des Kernels aus dem ISO.

`-march=x86-64-v3` setzt bei erzeugtem Code ein entsprechend ausgestattetes Zielsystem voraus. Das ist bei Tests auf älterer Hardware oder anderen virtuellen CPU-Modellen zu berücksichtigen. Compiler-Flags sind Teil des aktuellen Entwicklungsstands und können sich ändern.

## Ausführen und Testen

Das Makefile enthält ein optionales QEMU-Ziel:

```sh
make run
```

Dieses Ziel baut zunächst das ISO und startet QEMU mit einer konfigurierten Q35-Maschine, KVM, mehreren vCPUs sowie verschiedenen virtuellen Geräten. Vor der Verwendung müssen insbesondere der OVMF-Pfad und gegebenenfalls die KVM-/Hosteinstellungen im Makefile an die lokale Umgebung angepasst werden.

Das `run`-Ziel ist eine projektspezifische Entwicklungsumgebung, keine portable Test-Suite. Die Geräte werden zwar von QEMU bereitgestellt, daraus folgt jedoch nicht, dass alle entsprechenden Kernel-Treiber bereits vollständig implementiert oder funktionsfähig sind.

## Build-Artefakte entfernen

```sh
make clean
```

Entfernt `build/` und `os.iso`. `make distclean` ruft derzeit ebenfalls `clean` auf; die ISO-Eingabedateien werden dabei nicht entfernt.

## Entwicklung und Erweiterung

### Architekturbezogenen Code ergänzen

Architekturspezifische Start-, CPU-, Interrupt-, Speicher- oder andere hardwarenahe Implementierungen gehören in den entsprechenden Architekturbaum, aktuell also nach `src/arch/amd64/`. Das AMD64-Verzeichnis ist unter anderem nach `init`, `kernel`, `hal` und `drivers` gegliedert.

### Gemeinsam verwendbare Komponenten ergänzen

Code, der keine AMD64-spezifischen Operationen voraussetzt, gehört in die dafür vorgesehenen gemeinsamen Bereiche auf der Ebene von `src/arch`, beispielsweise `src/kernel`, `src/drivers`, `src/hal` oder `src/std`. Öffentliche beziehungsweise zwischen Modulen verwendete Header sind unter `src/include/` organisiert.

### Treiber anbinden

Treiber sollten für allgemeine Kernel-Dienste die STDDI-Deklarationen verwenden. Muss ein Treiber direkt mit architekturspezifischen Funktionen arbeiten, sollte diese Abhängigkeit klar in der Architekturimplementierung oder einer passenden Schnittstelle verbleiben, statt sie unbemerkt in gemeinsam verwendbaren Code einzuführen.

Der Build sammelt C- und Assemblerquellen aus den in `Makefile` festgelegten generischen und architekturspezifischen Quellbereichen. Neue Quellverzeichnisse müssen daher gegebenenfalls dort ergänzt werden.

## Lizenz und Projektstatus

Im Repository ist derzeit keine separate Lizenzdatei ausgewiesen. `Notice.txt` beschreibt Projektstruktur, Prinzipien und Ziele, ersetzt aber keine Lizenz. Vor einer Weiterverwendung oder Weiterverteilung sollte daher eine Lizenz ergänzt beziehungsweise mit dem Projektverantwortlichen geklärt werden.

---

**Ziel des Projekts:** ein eigenständiger, leistungsorientierter Kernel mit klarer Trennung zwischen architekturspezifischem Einstieg und gemeinsam verwendbaren Kernel- und Treiberkomponenten.