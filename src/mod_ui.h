#pragma once

#include <cstdio>
#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>
#include "ui/binds_page.h"

extern "C" {
#include "cfg.h"
#include "input.h"
#include "input_map.h"
int mod_life_value(unsigned category, unsigned slot);
void mod_life_name(unsigned category, unsigned slot, unsigned attachment, char out[64]);
void mod_life_request(unsigned category, unsigned slot, unsigned value,
                      const char *base, const char *attachment);
int mod_gear_locked(unsigned category, unsigned slot, const char *base, const char *attachment);
void mod_gear_lock(unsigned category, unsigned slot, const char *base, const char *attachment, int locked);
}

static const std::unordered_map<std::string, std::string> &gear_names() {
    static const std::unordered_map<std::string, std::string> result = [] {
        std::unordered_map<std::string, std::string> names;
        FILE *file = fopen("totk-mod-data/durability/gear-names.tsv", "r");
        if (!file) return names;
        char line[260];
        while (fgets(line, sizeof line, file)) {
            char actor[80], name[176];
            if (sscanf(line, "%79[^\t]\t%175[^\r\n]", actor, name) == 2) names[actor] = name;
        }
        fclose(file);
        return names;
    }();
    return result;
}

static std::string item_label(const char *const actors[2]) {
    std::string label;
    const auto &names = gear_names();
    for (unsigned part = 0; part < 2; part++) {
        const char *actor = actors[part];
        if (!*actor) continue;
        const auto found = names.find(actor);
        if (!label.empty()) label += " + ";
        label += found == names.end() ? actor : found->second;
    }
    return label;
}

static std::string item_label(unsigned category, unsigned slot) {
    char base[64], attachment[64];
    mod_life_name(category, slot, 0, base);
    mod_life_name(category, slot, 1, attachment);
    const char *names[] = {base, attachment};
    return item_label(names);
}

static void mod_tools() {
    if (ImGui::CollapsingHeader("调整装备耐久度")) {
        static int category = 2, slot = 1, new_life = 20;
        static const char *categories[] = {"武器", "弓", "盾"};
        if (ImGui::Combo("装备", &category, categories, 3)) slot = -1;
        char base[64] = {}, attachment[64] = {};
        if (slot >= 0) {
            mod_life_name(category, slot, 0, base);
            mod_life_name(category, slot, 1, attachment);
        }
        const char *selected_actors[] = {base, attachment};
        const std::string selected = item_label(selected_actors);
        const std::string selected_slot = selected.empty() ? "请选择装备"
                                        : selected + "  #" + std::to_string(slot + 1);
        const int slot_limit = category == 1 ? 28 : 40;
        if (ImGui::BeginCombo("槽位", selected_slot.c_str())) {
            for (int i = 0; i < slot_limit; ++i) {
                std::string label = item_label(category, i);
                const int life = mod_life_value(category, i);
                if (label.empty() || life <= 0) continue;
                label += "  #" + std::to_string(i + 1) + "  耐久度 " + std::to_string(life);
                label += "##item" + std::to_string(i);
                if (ImGui::Selectable(label.c_str(), slot == i)) {
                    slot = i;
                    new_life = life;
                    mod_life_name(category, slot, 0, base);
                    mod_life_name(category, slot, 1, attachment);
                }
            }
            ImGui::EndCombo();
        }
        int value = slot >= 0 ? mod_life_value(category, slot) : -1;
        if (value > 0) ImGui::Text("当前耐久度 %d", value);
        ImGui::InputInt("设置耐久度", &new_life);
        ImGui::BeginDisabled(value <= 0 || !*base || new_life < 1 || new_life > 9999);
        if (ImGui::Button("应用")) mod_life_request(category, slot, new_life, base, attachment);
        ImGui::EndDisabled();
        bool locked = value > 0 && mod_gear_locked(category, slot, base, attachment);
        ImGui::BeginDisabled(value <= 0 || !*base);
        if (ImGui::Checkbox("该装备是否无限耐久", &locked))
            mod_gear_lock(category, slot, base, attachment, locked);
        ImGui::EndDisabled();
    }
}
static void mod_ui_glyphs(ImFontGlyphRangesBuilder &builder) {
    builder.AddText("调整装备耐久度 武器 弓 盾 装备 槽位 请选择装备 当前耐久度 设置耐久度 应用 该装备是否无限耐久");
    for (const auto &entry : gear_names()) builder.AddText(entry.second.c_str());
}
