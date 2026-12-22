#include <assert.h>
#include <string.h>
#include "7ktel/sim_ui.h"

int main(void)
{
    assert(strcmp(ktel_sim_ui_label("absent"), "Aucune carte detectee") == 0);
    assert(strcmp(ktel_sim_ui_label("not_ready"),
                  "Carte inseree - initialisation en attente") == 0);
    assert(strcmp(ktel_sim_ui_label("pin_required"), "Code PIN requis") == 0);
    assert(strcmp(ktel_sim_ui_label("puk_required"), "Code PUK requis") == 0);
    assert(strcmp(ktel_sim_ui_label("ready"), "Carte SIM prete") == 0);
    assert(strcmp(ktel_sim_ui_label("error"), "Erreur de lecture SIM") == 0);
    assert(strcmp(ktel_sim_ui_label("unknown"), "Etat SIM inconnu") == 0);
    assert(strcmp(ktel_sim_ui_label(NULL), "Etat SIM inconnu") == 0);
    return 0;
}
