#ifndef AVIBE_WIZARD_H
#define AVIBE_WIZARD_H

/*
 * Projektassistent: Fenster "Neues Projekt" (Name, Ordner, Vorlage). Legt den
 * Projektordner mit src/ und inc/, Avibe.project, den Quelldateien der Vorlage
 * und einem erzeugten Makefile an. Das Oeffnen des neuen Projekts macht
 * main.c (wie bei "Projekt oeffnen").
 */

#include <exec/types.h>
#include <libraries/mui.h>

#define AVIBE_ID_WIZARD_CREATE  350
#define AVIBE_ID_WIZARD_CANCEL  351

#define AVIBE_WIZARD_DIRLEN     320

struct AvibeWizard
{
    Object *app;
    Object *window;
    Object *nameString;
    Object *dirString;
    Object *typeCycle;
};

void AvibeWizardInit(struct AvibeWizard *wizard);

/* Fenster bauen (noch nicht geoeffnet); NULL bei einem Fehler. */
Object *AvibeWizardCreateWindow(struct AvibeWizard *wizard);
void AvibeWizardAttach(struct AvibeWizard *wizard, Object *app);

/* Fenster oeffnen; initialDir = vorgeschlagener uebergeordneter Ordner. */
void AvibeWizardShow(struct AvibeWizard *wizard, CONST_STRPTR initialDir);

/*
 * ReturnID bearbeiten. TRUE, wenn sie zum Assistenten gehoerte. Wurde ein
 * Projekt angelegt, steht dessen Ordner in created (sonst leer).
 */
BOOL AvibeWizardHandle(struct AvibeWizard *wizard, LONG returnID,
                       char *created, ULONG createdSize);

#endif /* AVIBE_WIZARD_H */
