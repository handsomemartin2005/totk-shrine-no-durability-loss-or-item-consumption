#pragma once

void mod_pad(Cpu *c, uint64_t *buttons);
void mod_capture_life(uint64_t output, uint64_t field, uint64_t address);
int32_t mod_sync_pouch_life(uint64_t actor, uint64_t component, int32_t value);
uint32_t mod_apply_wear(uint64_t address, uint32_t value, unsigned is_delta, uint64_t caller);
int mod_protect_equipped(uint64_t component, unsigned amount);
