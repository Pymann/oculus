#ifndef PH_DOSE_H
#define PH_DOSE_H

#define PH_MAX_DOSE 100
#define max_dose_alias 100

typedef struct ph_dose_s { int amount; } PH_Dose;

int PH_DoseFor(int weight);
int dose_for_child(int weight);

#endif
