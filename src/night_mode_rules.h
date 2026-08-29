#pragma once
// Vrai si `hour` (0–23) tombe dans la plage de nuit [start, end).
// Gère le passage de minuit (22 → 6). start == end ⇒ jamais.
bool night_mode_is_time(int hour, int start, int end);
