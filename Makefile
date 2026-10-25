# Top-level Makefile für den Kernel-Build
# Annahmen:
# - Zielarchitektur: x86_64
# - C-Entry / Start-Symbol heißt `_start` (oder vom Assembler-Start gesetzt)
# - Assembler-Dateien mit .asm werden mit nasm -f elf64 übersetzt
# - Linken erfolgt mit ld und dem beiliegenden linker.ld
# Neustart 03.08.26 19:51

CC := clang
ASM := nasm
LD := clang

BUILD := build
OBJDIR := $(BUILD)/obj

ISO_DIR := iso
ISO_BOOT := $(ISO_DIR)/boot
LIMINE_DIR := limine

# Compiler- und Linker-Flags
# ich habe erhlich gesagt keine Ahnung wieso es bei manchen Flags
# zu Problemen kommt und teilweise zu kompletten abstürzen führt
# aber so lange es so funktioniert, lasse ich es so.
# 02.08.26 18:15


CFLAGS := -O3 \
    -g \
    -flto \
    -march=x86-64-v3 \
	-mno-sse -mno-sse2 -mno-mmx -mno-80387 -mno-avx -mno-avx2 \
    -ffreestanding \
    -fstack-protector-strong \
    -fomit-frame-pointer \
    -fno-plt \
    -falign-functions=32 \
    -falign-loops=32 \
    -finline-functions \
    -fno-asynchronous-unwind-tables \
    -mno-red-zone \
    -mcmodel=kernel \
	-Wall \
    -fno-pic \
    -fno-pie \
    -mstack-protector-guard=tls \
    -mstack-protector-guard-reg=gs \
    -mstack-protector-guard-offset=0 \
    -I src/include \
    -I src/acpi/uACPI/include

LDFLAGS := -nostdlib \
    -nostartfiles \
    -nodefaultlibs \
    -no-pie \
	-Wl,-O1 \
	-flto=auto \
    -T ldscripts/amd64.ld

# Zielarchitektur festlegen (Standard: x86_64)
ARCH ?= amd64

# Ordner-Pfade definieren
SRC_GENERIC := src/kernel src/std src/drivers src/hal
SRC_ARCH    := src/arch/$(ARCH)

# 1. C-Quelldateien sammeln (Generic + Spezifische Arch)
C_SRCS := $(shell find $(SRC_GENERIC) $(SRC_ARCH) -type f -name '*.c' 2>/dev/null)

# 2. NASM Assembler-Dateien (.asm) sammeln
ASM_SRCS := $(shell find $(SRC_GENERIC) $(SRC_ARCH) -type f -name '*.asm' 2>/dev/null)

# 3. Raw Assembler-Dateien (.s / .S) sammeln
ASM_S_SRCS := $(shell find $(SRC_GENERIC) $(SRC_ARCH) -type f \( -name '*.s' -o -name '*.S' \) 2>/dev/null)

# Generiere die Objektdatei-Pfade im build/ Ordner
C_OBJS     := $(patsubst src/%.c,$(OBJDIR)/%.o,$(C_SRCS))
ASM_OBJS   := $(patsubst src/%.asm,$(OBJDIR)/%.o,$(ASM_SRCS))
ASM_S_OBJS := $(patsubst src/%.s,$(OBJDIR)/%.o,$(ASM_S_SRCS))

OBJS := $(C_OBJS) $(ASM_OBJS) $(ASM_S_OBJS)

all: iso

$(ASM_OBJS): $(ASM_S_OBJS)

kernel: $(BUILD)/kernel.elf

$(BUILD)/kernel.elf: $(OBJS)
	@mkdir -p $(BUILD)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(OBJDIR)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR)/%.o: src/%.asm
	@mkdir -p $(@D)
	$(ASM) -f elf64 -I $(OBJDIR)/ $< -o $@

$(OBJDIR)/%.o: src/%.s
	@mkdir -p $(@D)
	# assemble raw binary into a .bin alongside the .o path
	$(ASM) -f bin -o $(patsubst %.o,%.bin,$@) $<
	# convert raw binary into an ELF64 object so the linker can include it
	objcopy -I binary -O elf64-x86-64 -B i386:x86-64 --rename-section .data=.smp $(patsubst %.o,%.bin,$@) $@
	# optional: remove intermediate .bin if you don't want to keep it
	-rm -f $(patsubst %.o,%.bin,$@)

iso: $(BUILD)/kernel.elf
	@echo "Creating clean Limine ISO..."
	rm -rf $(ISO_DIR)
	mkdir -p $(ISO_DIR)/boot
	
	cp $(BUILD)/kernel.elf $(ISO_DIR)/boot/kernel.elf
	
	# Wir erstellen die Config manuell mit printf, um JEDES Risiko von 
	# falschen Zeilenendungen oder Encoding-Fehlern auszuschließen.
	# Beachte: Die 4 Leerzeichen vor 'protocol' und 'path' sind wichtig!
	printf "/Mein OS\n    protocol: limine\n    path: boot():/boot/kernel.elf\n" > $(ISO_DIR)/limine.conf
	
	# Kopiere nur die absolut notwendigen Dateien
	cp $(LIMINE_DIR)/limine-bios.sys $(ISO_DIR)/boot/
	cp $(LIMINE_DIR)/limine-bios-cd.bin $(ISO_DIR)/boot/
	cp $(LIMINE_DIR)/limine-uefi-cd.bin $(ISO_DIR)/boot/

	xorriso -as mkisofs -b boot/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		--efi-boot boot/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		-joliet -rock \
		$(ISO_DIR) -o os.iso

	#$(LIMINE_DIR)/limine bios-install os.iso

# Simuliere über QEMU eine Komplizierte umgebung
run: iso
	qemu-system-x86_64 \
  -machine q35 \
  -cpu host,enforce \
  -enable-kvm \
  -m 4G \
  -smp 4 \
  -bios /home/danielh/Downloads/OVMF_CODE.fd \
  -cdrom os.iso \
  -serial stdio \
  \
  -device pcie-root-port,id=rp1,chassis=1,slot=1,bus=pcie.0 \
  -device pcie-root-port,id=rp2,chassis=2,slot=2,bus=pcie.0 \
  -device pcie-root-port,id=rp3,chassis=3,slot=3,bus=pcie.0 \
  -device pcie-root-port,id=rp4,chassis=4,slot=4,bus=pcie.0 \
  -device pcie-root-port,id=rp5,chassis=5,slot=5,bus=pcie.0 \
  \
  -device virtio-vga,disable-legacy=on,disable-modern=off,bus=rp1 \
  \
  -device nvme,serial=deadbeef,bus=rp2 \
  \
  -device qemu-xhci,id=xhci,bus=rp3 \
  -device usb-mouse,bus=xhci.0 \
  \
  -device virtio-net,disable-legacy=on,disable-modern=off,bus=rp4 \
  \
  -device e1000e,bus=rp5 \
  \
  -device ich9-intel-hda \
  -device hda-duplex
  #-no-reboot -no-shutdown

clean:
	rm -rf $(BUILD) os.iso

distclean: clean
	#rm -rf $(ISO_DIR)

.PHONY: all kernel iso run clean distclean

PXE_ROOT := /tmp/pxeboot
# Ersetze 'eth0' durch deine tatsächliche Schnittstelle (siehe 'ip link')
PXE_INTERFACE := enp1s0

.PHONY: deploy run-pxe

deploy: kernel
	@echo "--- Bereite PXE-Verzeichnis unter $(PXE_ROOT) vor ---"
	sudo mkdir -p $(PXE_ROOT)
	
	# Kernel kopieren
	sudo cp $(BUILD)/kernel.elf $(PXE_ROOT)/kernel.elf
	
	# Limine Bootloader kopieren (EFI-Version für PXE)
	sudo cp $(LIMINE_DIR)/BOOTX64.EFI $(PXE_ROOT)/bootx64.efi
	
	# PXE-spezifische limine.conf erstellen (Pfade relativ zum TFTP-Root)
	@printf "/Mein OS (PXE)\n    protocol: limine\n    path: boot():/kernel.elf\n" | sudo tee $(PXE_ROOT)/limine.conf > /dev/null
	
	# Rechte sicherstellen, damit dnsmasq die Dateien lesen darf
	sudo chmod -R 777 $(PXE_ROOT)
	@echo "--- Deployment abgeschlossen ---"
	sudo dnsmasq -i $(PXE_INTERFACE) \
		--port=0 \
		--enable-tftp \
		--tftp-root=$(PXE_ROOT) \
		--dhcp-range=192.168.1.50,192.168.1.100,12h \
		--dhcp-boot=bootx64.efi \
		--bind-dynamic \
		-d
