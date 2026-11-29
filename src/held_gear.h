#pragma once

static uint64_t component_at(uint64_t actor, unsigned component) {
    uint64_t components = map_read_ptr(actor + 0x228);
    return components ? map_read_ptr(components + 8ull * component) : 0;
}

static uint64_t held_actor(unsigned category) {
    static const unsigned link_offset[] = {0x28, 0x70, 0x88};
    if (category >= 3) return 0;
    uint64_t root = component_at(map_player(), 0x46);
    uint64_t link = map_read_ptr(root + link_offset[category]);
    return link ? map_read_ptr(link + 0x40) : 0;
}
