#include <stdatomic.h>
#include <stdio.h>
#include "cpu.h"
#include "host.h"
#include "input.h"
#include "platform/platform.h"
#include "hooks.h"
#include "player.h"

extern void f_7000db4598(Cpu *);
extern void f_7002416310(Cpu *);
static _Atomic int life_slots[3][40];
static PlatMutex life_update_mutex = PLAT_MUTEX_INIT;
static struct LifeUpdate {
    unsigned value;
    char base[64], attachment[64];
} life_updates[3][40];
static _Atomic int life_ready;
static _Atomic unsigned gear_wear_logs;
static const uint32_t life_key[] = {0x8b12d062, 0x60589200, 0xc3416d19};

static _Thread_local uint64_t life_guest_output;
static _Thread_local uint64_t life_guest_field;
static _Thread_local uint64_t life_guest_address;
static _Thread_local int life_manual_edit;
void mod_capture_life(uint64_t output, uint64_t field, uint64_t address) {
    if (life_guest_output && output == life_guest_output && mem_guest_readable(field, 0x40)
        && mem_guest_readable(address, 4)) {
        life_guest_field = field;
        life_guest_address = address;
    }
}

static int life_get(Cpu *current, unsigned key, unsigned index) {
    uint64_t mgr = map_read_ptr(0x7004721b98ull);
    if (!mgr || !mem_guest_readable(mgr, 0x160)) return -1;
    Cpu call = *current;
    call.sp -= 16;
    ST32(call.sp, (uint32_t)-1);
    call.x[0] = mgr;
    call.x[1] = call.sp;
    call.x[2] = key;
    call.x[3] = index;
    life_guest_field = life_guest_address = 0;
    life_guest_output = call.sp;
    f_7000db4598(&call);
    life_guest_output = 0;
    return (int32_t)LD32(current->sp - 16);
}

static void set_held_durability(Cpu *current, unsigned key, unsigned index, unsigned value);

static void life_set(Cpu *current, unsigned key, unsigned index, unsigned value) {
    int old = life_get(current, key, index);
    if (old <= 0 || !life_guest_field || !life_guest_address || old == (int)value) return;
    Cpu call = *current;
    call.x[0] = life_guest_field;
    call.x[1] = (uint32_t)((int)value - old);
    call.x[2] = index;
    // Update the save-backed array immediately as well as the live array.
    call.x[3] = 1;
    life_manual_edit = 1;
    f_7002416310(&call);
    life_manual_edit = 0;
    set_held_durability(current, key, index, value);
}

int mod_life_value(unsigned category, unsigned slot) {
    if (!atomic_load(&life_ready) || category >= 3 || slot >= 40) return -1;
    return atomic_load(&life_slots[category][slot]);
}
static const uint32_t item_name_key[] = {0x65efd0be, 0x791c4a0b, 0x273190f4};
static const uint32_t item_attach_key[] = {0x80707cad, 0, 0xc95833d9};
static const uint32_t equipped_keys[] = {0xb80e3dbb, 0x2cf18d2b, 0x350ad90e};
static _Atomic unsigned live_names[3][40][2][16];
static _Atomic uint64_t pouch_life_address[3][40];
static _Atomic int equipped_slots[3] = {-1, -1, -1};
static PlatMutex durability_lock_mutex = PLAT_MUTEX_INIT;
static struct DurabilityLock {
    char base[64], attachment[64];
    int setting;
} durability_locks[3][40];

static int item_field(uint32_t hash, unsigned index, char out[64]);

static int rock_shield(const char *base, const char *attachment) {
    return !strcmp(base, "Weapon_Shield_103") && !strcmp(attachment, "Item_Enemy_137");
}

static int durability_lock_matches(const struct DurabilityLock *lock, const char *base,
                                   const char *attachment) {
    return !strcmp(lock->base, base) && !strcmp(lock->attachment, attachment);
}

int mod_gear_locked(unsigned category, unsigned slot, const char *base, const char *attachment) {
    if (category >= 3 || slot >= 40 || !*base) return 0;
    plat_mutex_lock(&durability_lock_mutex);
    const struct DurabilityLock *lock = &durability_locks[category][slot];
    int setting = durability_lock_matches(lock, base, attachment) ? lock->setting : 0;
    plat_mutex_unlock(&durability_lock_mutex);
    return setting ? setting > 0 : category == 2 && rock_shield(base, attachment);
}

void mod_gear_lock(unsigned category, unsigned slot, const char *base, const char *attachment,
                   int locked) {
    if (category >= 3 || slot >= 40 || !*base) return;
    plat_mutex_lock(&durability_lock_mutex);
    struct DurabilityLock *lock = &durability_locks[category][slot];
    snprintf(lock->base, sizeof lock->base, "%s", base);
    snprintf(lock->attachment, sizeof lock->attachment, "%s", attachment);
    lock->setting = locked ? 1 : -1;
    plat_mutex_unlock(&durability_lock_mutex);
}

static int pouch_item_locked(unsigned category, unsigned slot) {
    char base[64], attachment[64] = {0};
    if (!item_field(item_name_key[category], slot, base)) return 0;
    item_field(item_attach_key[category], slot, attachment);
    return mod_gear_locked(category, slot, base, attachment);
}

static void copy_live_item(unsigned category, unsigned slot, unsigned attachment, const char value[64]) {
    for (unsigned i = 0; i < 16; i++) {
        uint32_t word;
        memcpy(&word, value + 4 * i, sizeof word);
        atomic_store(&live_names[category][slot][attachment][i], word);
    }
}

void mod_life_name(unsigned category, unsigned slot, unsigned attachment, char out[64]) {
    memset(out, 0, 64);
    if (category >= 3 || slot >= 40 || attachment >= 2) return;
    for (unsigned i = 0; i < 16; i++) {
        uint32_t word = atomic_load(&live_names[category][slot][attachment][i]);
        memcpy(out + 4 * i, &word, sizeof word);
    }
    out[63] = 0;
}

void mod_life_request(unsigned category, unsigned slot, unsigned value,
                      const char *base, const char *attachment) {
    if (category >= 3 || slot >= (category == 1 ? 28u : 40u) || value < 1 || value > 9999)
        return;
    struct LifeUpdate request = {.value = value};
    snprintf(request.base, sizeof request.base, "%s", base);
    snprintf(request.attachment, sizeof request.attachment, "%s", attachment);
    plat_mutex_lock(&life_update_mutex);
    life_updates[category][slot] = request;
    plat_mutex_unlock(&life_update_mutex);
}

#include "held_gear.h"

static uint64_t held_life_component(unsigned category) {
    uint64_t actor = held_actor(category);
    return actor ? component_at(actor, 0x5f) : 0;
}

static uint64_t life_record(uint64_t component, unsigned offset) {
    if (!component) return 0;
    uint64_t record = map_read_ptr(component + offset);
    return record && mem_guest_readable(record + 8, 4) ? record + 8 : 0;
}

static _Atomic uint64_t initializing_gear[3];

int32_t mod_sync_pouch_life(uint64_t actor, uint64_t component, int32_t value) {
    static _Thread_local struct {
        uint64_t component;
        int32_t loaded_life;
        int32_t native_limit;
        unsigned observed_ms;
    } initial[3];
    if (!actor || value <= 0 || value > 9999) return value;
    uint64_t max = life_record(component, 0x1838);
    if (!max) return value;
    int32_t previous_max = (int32_t)LD32(max);
    if (previous_max <= 0) return value;
    uint64_t name = map_read_ptr(actor + 0x218);
    if (!name || !mem_guest_readable(name, 64)) return value;
    const char *item = (const char *)(uintptr_t)name;
    if (memcmp(item, "Weapon_", 7)) return value;
    unsigned category = !memcmp(item, "Weapon_Bow_", 11) ? 1 :
                        !memcmp(item, "Weapon_Shield_", 14) ? 2 : 0;
    if (actor != held_actor(category)) return value;
    unsigned now = (unsigned)(frame_step_world_us() / 1000);
    uint64_t initializing = component;
    if (initial[category].component == component &&
        now - initial[category].observed_ms <= 150 &&
        value == initial[category].native_limit) {
        uint64_t life = life_record(component, 0x1830);
        if (life && LD32(life) == (uint32_t)value &&
            atomic_compare_exchange_strong(&initializing_gear[category], &initializing, 0)) {
            value = initial[category].loaded_life;
            initial[category].component = 0;
            ST32(max, (uint32_t)value);
            ST32(life, (uint32_t)value);
            rt_log("mods: restored loaded equipment life actor=%.63s life=%d", item, value);
            return value;
        }
    }
    if (initial[category].component != component ||
        value != initial[category].loaded_life || now - initial[category].observed_ms > 150) {
        uint64_t expired = initial[category].component;
        if (expired) atomic_compare_exchange_strong(&initializing_gear[category], &expired, 0);
        initial[category].component = 0;
    }
    if (value > previous_max) {
        // Actor initialization can rebuild current life after the first pouch sync.
        initial[category].component = component;
        initial[category].loaded_life = value;
        initial[category].native_limit = previous_max;
        initial[category].observed_ms = now;
        atomic_store(&initializing_gear[category], component);
        ST32(max, (uint32_t)value);
    }
    return value;
}

static void set_held_durability(Cpu *c, unsigned key, unsigned slot, unsigned value) {
    for (unsigned category = 0; category < 3; category++) {
        if (key != life_key[category] || life_get(c, equipped_keys[category], 0) != (int)slot) continue;
        uint64_t actor = held_actor(category);
        char expected[64];
        uint64_t name = map_read_ptr(actor + 0x218);
        if (!item_field(item_name_key[category], slot, expected) || !name ||
            !mem_guest_readable(name, strlen(expected) + 1) ||
            strcmp((const char *)(uintptr_t)name, expected)) return;
        uint64_t life = held_life_component(category);
        uint64_t current = life_record(life, 0x1830);
        uint64_t capacity = life_record(life, 0x1838);
        if (!current || !capacity || (int32_t)LD32(current) <= 0) return;
        if (value > LD32(capacity)) ST32(capacity, value);
        ST32(current, value);
        rt_log("mods: equipped durability changed category=%u slot=%u life=%u", category, slot, value);
    }
}

static void inventory_tick(Cpu *c, unsigned t) {
    static unsigned last;
    if (t - last < 400) return;
    last = t;
    struct LifeUpdate pending[3][40];
    plat_mutex_lock(&life_update_mutex);
    memcpy(pending, life_updates, sizeof pending);
    memset(life_updates, 0, sizeof life_updates);
    plat_mutex_unlock(&life_update_mutex);
    for (unsigned category = 0; category < 3; category++) {
        const int equipped = life_get(c, equipped_keys[category], 0);
        atomic_store(&equipped_slots[category], equipped);
        unsigned size = category == 1 ? 28 : 40;
        for (unsigned slot = 0; slot < size; slot++) {
            char item[64] = {0}, attachment[64] = {0};
            item_field(item_name_key[category], slot, item);
            item_field(item_attach_key[category], slot, attachment);
            const struct LifeUpdate *edit = &pending[category][slot];
            if (edit->value) {
                if (life_get(c, life_key[category], slot) <= 0 || !*item) {
                    rt_log("mods: skipped durability edit for empty or broken equipment category=%u slot=%u",
                           category, slot);
                } else if (strcmp(item, edit->base) || strcmp(attachment, edit->attachment)) {
                    rt_log("mods: skipped durability edit for changed equipment category=%u slot=%u",
                           category, slot);
                } else {
                    life_set(c, life_key[category], slot, edit->value);
                    rt_log("mods: life category=%u slot=%u requested=%u readback=%d",
                           category, slot, edit->value, life_get(c, life_key[category], slot));
                }
            }
            int life = life_get(c, life_key[category], slot);
            atomic_store(&pouch_life_address[category][slot], life > 0 && *item ? life_guest_address : 0);
            plat_mutex_lock(&durability_lock_mutex);
            struct DurabilityLock *lock = &durability_locks[category][slot];
            if (lock->setting && (life <= 0 || !durability_lock_matches(lock, item, attachment)))
                lock->setting = 0;
            plat_mutex_unlock(&durability_lock_mutex);
            int previous = atomic_exchange(&life_slots[category][slot], life);
            if (atomic_load(&life_ready) && previous != life && (previous > 0 || life > 0))
                rt_log("mods: inventory changed category=%u slot=%u life %d -> %d", category, slot, previous, life);
            copy_live_item(category, slot, 0, item);
            copy_live_item(category, slot, 1, attachment);
        }
    }
    atomic_store(&life_ready, 1);
}

void mod_pad(Cpu *c, uint64_t *buttons) {
    (void)buttons;
    const int64_t elapsed = frame_step_world_us();
    if (elapsed > 0) inventory_tick(c, (unsigned)(elapsed / 1000));
}

// GameDataMgr 1.2.1 String64Array hash table and fixed-string elements.
static int item_field(uint32_t hash, unsigned index, char out[64]) {
    uint64_t mgr = map_read_ptr(0x7004721b98ull);
    if (!hash || !mgr || !mem_guest_readable(mgr + 0x670, 0x20)) return 0;
    unsigned fields = LD32(mgr + 0x670);
    uint64_t data = map_read_ptr(mgr + 0x678);
    uint64_t table = map_read_ptr(mgr + 0x680);
    unsigned capacity = LD32(mgr + 0x68c);
    if (!data || !table || !capacity || capacity > 8192 ||
        !mem_guest_readable(table, 8ull * capacity)) return 0;
    unsigned bucket = hash % capacity;
    for (unsigned count = 0; count < capacity; count++) {
        uint64_t entry = table + 8ull * bucket;
        uint32_t key = LD32(entry);
        if (key == 0) return 0;
        if (key == hash) {
            unsigned field = LD32(entry + 4);
            uint64_t array = data + 0x90ull * field;
            if (field >= fields || !mem_guest_readable(array + 0x70, 16)
                || index >= LD32(array + 0x70)) return 0;
            uint64_t elements = map_read_ptr(array + 0x78);
            uint64_t text = elements ? map_read_ptr(elements + 0x50ull * index) : 0;
            if (!text || !mem_guest_readable(text, 64)) return 0;
            memcpy(out, (void *)(uintptr_t)text, 64);
            out[63] = 0;
            return 1;
        }
        if (++bucket == capacity) bucket = 0;
    }
    return 0;
}

uint32_t mod_apply_wear(uint64_t address, uint32_t value, unsigned is_delta, uint64_t caller) {
    (void)caller;
    if (life_manual_edit || !address || (int32_t)value < 0 || !is_delta)
        return value;
    for (unsigned category = 0; category < 3; category++) {
        const int slot = atomic_load(&equipped_slots[category]);
        if (slot < 0 || slot >= 40 ||
            address != atomic_load_explicit(&pouch_life_address[category][slot], memory_order_relaxed))
            continue;
        const unsigned old = LD32(address);
        if ((int32_t)old > 0 && value < old && pouch_item_locked(category, (unsigned)slot)) return old;
    }
    return value;
}

int mod_protect_equipped(uint64_t component, unsigned amount) {
    if (!amount || !component) return 0;
    // A native wear event must never be mistaken for the initialization clamp.
    for (unsigned category = 0; category < 3; category++) {
        if (atomic_load_explicit(&initializing_gear[category], memory_order_relaxed) == component) {
            uint64_t wearing = component;
            atomic_compare_exchange_strong(&initializing_gear[category], &wearing, 0);
        }
    }
    for (unsigned category = 0; category < 3; category++) {
        const int slot = atomic_load(&equipped_slots[category]);
        if (slot < 0 || slot >= (category == 1 ? 28 : 40)) continue;
        const int locked = pouch_item_locked(category, (unsigned)slot);
        if (!locked) continue;
        const uint64_t actor = held_actor(category);
        if (!actor || component != component_at(actor, 0x5f)) continue;
        const uint64_t actor_name = map_read_ptr(actor + 0x218);
        char item[64];
        if (!actor_name || !item_field(item_name_key[category], (unsigned)slot, item) ||
            !mem_guest_readable(actor_name, strlen(item) + 1) ||
            strcmp((const char *)(uintptr_t)actor_name, item)) return 0;
        if (atomic_fetch_add(&gear_wear_logs, 1) < 20) {
            uint64_t life = life_record(component, 0x1830);
            rt_log("mods: native gear wear category=%u slot=%d amount=%u life=%u lock=%d",
                   category, slot, amount, life ? LD32(life) : 0, locked);
        }
        return locked;
    }
    return 0;
}
