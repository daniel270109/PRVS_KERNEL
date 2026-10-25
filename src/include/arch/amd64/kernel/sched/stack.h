/* Stack Info auserhalb des Thread Bereiches
 * Ich habe nicht wirklich gewusst wie ich diese Datei nennen sollte
 * Um sie zusammenzufassen: Hier stehen alle Dinge die den Aktuellen
 * Stack betreffen ohne dabei die Thread API zu beanspruchen 
 * 
 * Die Thread API kann zwar diese Datei verwenden, aber diese Datei 
 * selbst sollte ohne die Thread API klar kommen. 
 * Ich weis nicht in welchen ordner ich das tun soll, deswegen ist
 * es in dem Kompartment welches am meisten mit den Stacks arbeitet:
 * sched
 *
 * Eventuell wird diese Datei nochmal bewegt werden oder umbenannt werden
 * falls sich hierdraus ein ganzes subsystem entwickelt */

#pragma once
#include <stdint.h>
#include <arch/amd64/kernel/std.h>

/**
 * @brief Gibt die aktuelle Stack Adresse aus
 * @warning Auf diese Adresse selbst sollte niemals einfach zugegriffen werden
 * @return Virtuelle Stack Adresse */
static inline uintptr_t stack_get_curr_addr(){
    uint64_t addr;
    asm("mov rsp, %0" : "=r"(addr));
    return ADDR(addr);
}

/**
 * @brief Gibt die vergebene Stack Adresse aus
 * @note Die vergebene Stack Adresse sollte die Adresse sein auf welcher der Code gerade läuft (aber nicht immer muss)
 * @warning Auf diese Adresse selbst sollte niemals einfach zugegriffen werden
 * @return Die Virtuelle Vergebene Stack Adresse */
/*static inline uintptr_t stack_get_asgnd_addr(){
    uint64_t addr;
    asm("movl %%gs:32, %0" : "=r"(addr));
    return ADDR(addr);
}
    Ausgeklammert weil ich dahinter bisher kein sinn sehe
*/