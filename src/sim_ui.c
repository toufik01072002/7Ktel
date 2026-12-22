#include <string.h>
#include "7ktel/sim_ui.h"

const char *ktel_sim_ui_label(const char *state)
{
    if (!state) return "Etat SIM inconnu";
    if (strcmp(state, "absent") == 0) return "Aucune carte detectee";
    if (strcmp(state, "not_ready") == 0) return "Carte inseree - initialisation en attente";
    if (strcmp(state, "pin_required") == 0) return "Code PIN requis";
    if (strcmp(state, "puk_required") == 0) return "Code PUK requis";
    if (strcmp(state, "ready") == 0) return "Carte SIM prete";
    if (strcmp(state, "error") == 0) return "Erreur de lecture SIM";
    return "Etat SIM inconnu";
}
