#include "vn_engine.hpp"

#include "soft_ui.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace lr {
namespace {

constexpr int kScreenW = 480;
constexpr int kScreenH = 272;

void fill(SDL_Renderer *r, int x, int y, int w, int h, std::uint8_t cr, std::uint8_t cg, std::uint8_t cb,
          std::uint8_t ca) {
    SDL_Rect rect{x, y, w, h};
    SDL_SetRenderDrawColor(r, cr, cg, cb, ca);
    SDL_RenderFillRect(r, &rect);
}

std::string lower_str(std::string s) {
    for (char &c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::size_t utf8_snap_len(const std::string &s, std::size_t budget) {
    if (budget >= s.size())
        return s.size();
    std::size_t n = budget;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0u) == 0x80u)
        --n;
    return n;
}

Rgba character_dialogue_color(const std::string &speaker, bool dark_bg, Rgba fallback) {
    if (speaker.empty())
        return fallback;
    const std::string s = lower_str(speaker);
    if (s.find("kyoji") != std::string::npos)
        return dark_bg ? Rgba{216, 232, 250, 255} : Rgba{42, 74, 128, 255};
    if (s.find("akane") != std::string::npos)
        return dark_bg ? Rgba{252, 200, 198, 255} : Rgba{168, 48, 52, 255};
    if (s.find("aoi") != std::string::npos)
        return dark_bg ? Rgba{198, 224, 252, 255} : Rgba{46, 86, 152, 255};
    if (s.find("kiika") != std::string::npos)
        return dark_bg ? Rgba{236, 202, 248, 255} : Rgba{118, 48, 138, 255};
    if (s.find("yuka") != std::string::npos)
        return dark_bg ? Rgba{250, 218, 232, 255} : Rgba{146, 62, 102, 255};
    if (s.find("yamiko") != std::string::npos)
        return dark_bg ? Rgba{224, 212, 242, 255} : Rgba{88, 58, 124, 255};
    if (s.find("gore") != std::string::npos)
        return dark_bg ? Rgba{255, 168, 168, 255} : Rgba{168, 22, 28, 255};
    if (s.find("shinta") != std::string::npos || s.find("yoshiki") != std::string::npos)
        return dark_bg ? Rgba{208, 236, 212, 255} : Rgba{42, 108, 68, 255};
    if (s.find("yukari") != std::string::npos || s.find("mashiro") != std::string::npos)
        return dark_bg ? Rgba{244, 224, 188, 255} : Rgba{118, 82, 34, 255};
    if (s.find("sadashima") != std::string::npos)
        return dark_bg ? Rgba{232, 220, 200, 255} : Rgba{92, 74, 48, 255};
    return fallback;
}

SDL_Texture *g_clown_mos_tex = nullptr;
SDL_Renderer *g_clown_mos_ren = nullptr;

} // namespace

void VnEngine::clear_render_fx_textures() {
    if (g_clown_mos_tex != nullptr) {
        SDL_DestroyTexture(g_clown_mos_tex);
        g_clown_mos_tex = nullptr;
        g_clown_mos_ren = nullptr;
    }
}

void VnEngine::render_choices(float elapsed) const {
    (void)elapsed;
    if (pending_choices_.empty())
        return;
    SoftText &st = soft_text();
    const int count = static_cast<int>(pending_choices_.size());
    constexpr int kStageW = 362;
    constexpr int kStageX = (kScreenW - kStageW) / 2;
    const int pad_x = 14;
    const int text_max_w = kStageW - pad_x * 2 - 14;

    struct Layout {
        std::vector<std::string> lines;
        int font_sz{};
        int line_h{};
        int bh{};
    };
    std::vector<Layout> layouts(static_cast<std::size_t>(count));
    int total_h = 0;
    for (int i = 0; i < count; ++i) {
        const std::string &lbl = pending_choices_[static_cast<std::size_t>(i)].text;
        Layout &ly = layouts[static_cast<std::size_t>(i)];
        ly.font_sz = 11;
        ly.line_h = 13;
        ly.lines = st.wrap_px(lbl, text_max_w, ly.font_sz, FontKind::Body);
        if (ly.lines.size() > 1u) {
            ly.font_sz = 10;
            ly.line_h = 12;
            ly.lines = st.wrap_px(lbl, text_max_w, ly.font_sz, FontKind::Body);
        }
        if (ly.lines.empty())
            ly.lines.push_back(lbl);
        if (ly.lines.size() > 2u)
            ly.lines.resize(2u);
        ly.bh = std::max(18, 4 + static_cast<int>(ly.lines.size()) * ly.line_h);
        total_h += ly.bh + 3;
    }

    // Authentic PC bottom panel ("Select Your Future") anchored inside the 4:3 stage.
    const int panel_h = std::min(kScreenH - 24, total_h + 22);
    const int panel_y = kScreenH - panel_h - (textbox_prefs_.show_quick_bar ? 15 : 2);
    ui_fill(renderer_, kStageX, panel_y, kStageW, panel_h, {22, 16, 12, 212});
    ui_fill(renderer_, kStageX, panel_y, kStageW, 1, {196, 148, 108, 210});
    ui_fill(renderer_, kStageX, panel_y + 2, kStageW, 1, {146, 108, 76, 120});
    ui_fill(renderer_, kStageX, panel_y + panel_h - 1, kStageW, 1, {196, 148, 108, 180});

    // "Select Your Future" badge at top-left of panel (matching PC ta_meswin02)
    ui_fill(renderer_, kStageX + 12, panel_y - 7, 114, 13, {36, 20, 14, 236});
    ui_fill(renderer_, kStageX + 12, panel_y - 7, 114, 1, {226, 168, 114, 225});
    st.draw_outlined(kStageX + 18, panel_y - 6, "Select Your Future", {252, 232, 204, 255}, {14, 8, 6, 255}, 9,
                     FontKind::Title);

    int cur_y = panel_y + 12;
    for (int i = 0; i < count; ++i) {
        const bool sel = (i == choice_sel_);
        const Layout &ly = layouts[static_cast<std::size_t>(i)];
        if (sel) {
            ui_fill(renderer_, kStageX + 8, cur_y, kStageW - 16, ly.bh, {128, 34, 38, 185});
            ui_fill(renderer_, kStageX + 8, cur_y, 3, ly.bh, {244, 194, 112, 245});
        }
        const Rgba txt_c = sel ? Rgba{255, 248, 234, 255} : Rgba{228, 218, 210, 232};
        const Rgba out_c{10, 6, 6, 255};
        int ty = cur_y + (ly.bh - static_cast<int>(ly.lines.size()) * ly.line_h) / 2;
        for (const std::string &ln : ly.lines) {
            st.draw_outlined(kStageX + pad_x + 4, ty, ln, txt_c, out_c, ly.font_sz, FontKind::Body);
            ty += ly.line_h;
        }
        cur_y += ly.bh + 3;
    }
}

void VnEngine::render_backlog() const {
    SoftText &st = soft_text();
    const Rgba bg = light_theme_ ? Rgba{255, 250, 248, 244} : Rgba{22, 8, 12, 244};
    const Rgba outer = light_theme_ ? Rgba{188, 36, 56, 228} : Rgba{216, 52, 74, 224};
    const Rgba inner = light_theme_ ? Rgba{198, 118, 126, 150} : Rgba{228, 174, 86, 118};
    const Rgba title_c = light_theme_ ? Rgba{168, 28, 46, 255} : Rgba{248, 206, 124, 255};
    const Rgba txt_c = light_theme_ ? Rgba{44, 16, 22, 255} : Rgba{255, 242, 236, 255};
    const Rgba muted_c = light_theme_ ? Rgba{108, 62, 70, 255} : Rgba{224, 182, 176, 255};
    const Rgba line_c = light_theme_ ? Rgba{198, 118, 126, 178} : Rgba{178, 44, 62, 156};
    const Rgba sel_bg = light_theme_ ? Rgba{246, 222, 222, 224} : Rgba{104, 22, 34, 224};

    // Fast flat-rect frame (<30 draw calls/frame instead of 668 DrawPoint/FillRect storm on PSP GU!)
    constexpr int bx = 12, by = 10, bw = kScreenW - 24, bh = kScreenH - 20;
    ui_fill(renderer_, bx, by, bw, bh, bg);
    ui_fill(renderer_, bx, by, bw, 2, outer);
    ui_fill(renderer_, bx, by + bh - 2, bw, 2, outer);
    ui_fill(renderer_, bx, by, 2, bh, outer);
    ui_fill(renderer_, bx + bw - 2, by, 2, bh, outer);
    ui_fill(renderer_, bx + 4, by + 4, bw - 8, 1, inner);
    ui_fill(renderer_, bx + 4, by + bh - 5, bw - 8, 1, inner);

    st.draw(26, 16, "Backlog", title_c, 15, FontKind::Title);
    st.draw(198, 20, "D-Pad: Select   X: Jump/Voice   O: Close", muted_c, 9, FontKind::Body);
    ui_fill(renderer_, 24, 37, kScreenW - 48, 1, line_c);

    if (backlog_.empty()) {
        st.draw_center(kScreenW / 2, 122, "No dialogue lines yet.", muted_c, 12, FontKind::Body);
        return;
    }

    const int n = static_cast<int>(backlog_.size());
    const int win_end = std::min(n, std::max(4, backlog_sel_ + 2));
    const int win_start = std::max(0, win_end - 4);
    int y = 44;
    for (int i = win_start; i < win_end && y < kScreenH - 28; ++i) {
        const BacklogEntry &e = backlog_[static_cast<std::size_t>(i)];
        const bool is_sel = (i == backlog_sel_);
        const auto lines = st.wrap_px(e.line, kScreenW - 78, 11, FontKind::Body);
        const int shown_lines = std::min<int>(static_cast<int>(lines.size()), 2);
        const int block_h = (e.speaker.empty() ? 4 : 18) + shown_lines * 13 + 4;
        if (is_sel) {
            ui_fill(renderer_, 24, y - 2, kScreenW - 48, block_h, sel_bg);
            ui_fill(renderer_, 24, y - 2, 3, block_h, title_c);
        }
        if (!e.speaker.empty()) {
            st.draw(36, y, e.speaker + (e.voice.empty() ? "" : "  [Voice]"), title_c, 11, FontKind::Body);
            y += 14;
        }
        for (int li = 0; li < shown_lines && y < kScreenH - 24; ++li) {
            st.draw(36, y, lines[static_cast<std::size_t>(li)], txt_c, 11, FontKind::Body);
            y += 13;
        }
        if (i + 1 < win_end && y < kScreenH - 36)
            ui_fill(renderer_, 32, y + 5, kScreenW - 64, 1, line_c);
        y += 11;
    }
}

void VnEngine::render_quick_bar(const UiTheme &theme) const {
    if (!textbox_prefs_.show_quick_bar)
        return;
    const TextBoxPalette pal = resolve_textbox_palette(theme, textbox_prefs_);
    const bool is_orig = (textbox_prefs_.style == BoxStyleId::Original);
    const Rgba bg = is_orig ? Rgba{14, 4, 8, 200}
                            : (pal.dark_bg ? Rgba{16, 20, 44, 212} : Rgba{250, 252, 255, 224});
    const Rgba out = is_orig ? Rgba{204, 152, 76, 130}
                             : (pal.dark_bg ? Rgba{160, 162, 220, 175} : Rgba{106, 148, 216, 195});
    const Rgba idle = is_orig ? Rgba{244, 226, 208, 232}
                              : (pal.dark_bg ? Rgba{236, 238, 252, 248} : Rgba{40, 56, 94, 248});
    const int w = is_orig ? 362 : 456, h = 15;
    const int x = (kScreenW - w) / 2;
    const int y = kScreenH - 15;
    if (is_orig) {
        ui_fill(renderer_, x, y, w, h, bg);
        ui_fill(renderer_, x, y, w, 1, out);
    } else {
        ui_fill_round_rect(renderer_, x, y, w, h, 7, bg);
        ui_stroke_round_rect(renderer_, x, y, w, h, 7, out);
    }

    auto bind_icon = [](PspBindId id) -> ButtonIcon {
        switch (id) {
        case PspBindId::Cross:
            return ButtonIcon::Cross;
        case PspBindId::Circle:
            return ButtonIcon::Circle;
        case PspBindId::Triangle:
            return ButtonIcon::Triangle;
        case PspBindId::Square:
            return ButtonIcon::Square;
        case PspBindId::LTrigger:
            return ButtonIcon::L;
        case PspBindId::RTrigger:
            return ButtonIcon::R;
        case PspBindId::Start:
            return ButtonIcon::Start;
        case PspBindId::Select:
            return ButtonIcon::Select;
        default:
            return ButtonIcon::Cross;
        }
    };

    // Reflect live remapped Controls settings so the legend always matches actual buttons.
    std::vector<PromptItem> items = {
        {ButtonIcon::Arrows, "Back/Skip"},
        {ButtonIcon::Dpad, "Voice"},
        {bind_icon(ctrl_prefs_.backlog), "Log"},
        {bind_icon(ctrl_prefs_.hide_ui), "UI"},
        {bind_icon(ctrl_prefs_.auto_mode), auto_mode_ ? "AUTO*" : "Auto"},
        {ButtonIcon::LR, "Scene"},
        {bind_icon(ctrl_prefs_.cancel), "Menu"},
    };
    ui_draw_prompt_bar_center(renderer_, kScreenW / 2, y + h / 2, items, idle, 8, 8);
}

void draw_styled_textbox(SDL_Renderer *r, const UiTheme &theme, const TextBoxPrefs &prefs,
                         const std::string &speaker, const std::string &text, float elapsed,
                         bool show_advance_prompt, bool is_end_msg, std::size_t visible_chars) {
    SoftText &st = soft_text();
    struct BypassGuiFontGuard {
        SoftText &s;
        explicit BypassGuiFontGuard(SoftText &st_) : s(st_) { s.set_bypass_gui_font(true); }
        ~BypassGuiFontGuard() { s.set_bypass_gui_font(false); }
    } bypass_guard(st);
    const TextBoxPalette pal = resolve_textbox_palette(theme, prefs);
    const FontKind body_kind = display_font_kind(prefs.display_font);
    const Rgba line_color =
        prefs.color_text ? character_dialogue_color(speaker, pal.dark_bg, pal.text) : pal.text;

    int bw = 456, bh = 80, font_sz = 12, line_h = 16, max_lines = 4;
    if (prefs.size == BoxSizeId::Compact) {
        bw = 440;
        bh = 62;
        font_sz = 11;
        line_h = 14;
        max_lines = 3;
    } else if (prefs.size == BoxSizeId::Large) {
        bw = 464;
        bh = 98;
        font_sz = 13;
        line_h = 17;
        max_lines = 5;
    }
    if (prefs.gui_font_scale >= 2) {
        line_h += 1;
        bh += max_lines;
    }

    if (prefs.style == BoxStyleId::Original) {
        // Gore Screaming Show authentic PC textbox (verified against live gss.exe in Xvfb):
        // sleek translucent dark charcoal band flush with the bottom of the 4:3 (362px) stage,
        // single crisp silver-white glowing hairline along the top edge, NO side borders/diamonds,
        // speaker name rendered cleanly INSIDE the top-left of the band in pure white.
        bw = 362;
        const int pad_x = 18;
        const int pad_y = (prefs.size == BoxSizeId::Compact) ? 7 : 9;
        const int eff_line_h = (prefs.size == BoxSizeId::Compact) ? 13 : 14;
        const int sp_row_h = speaker.empty() ? 0 : 15;
        const std::vector<std::string> wrapped =
            is_end_msg ? std::vector<std::string>{} : st.wrap_px(text, bw - pad_x * 2, font_sz, body_kind);
        const int orig_max_lines = std::max(max_lines, 7);
        const int draw_lines = is_end_msg ? 2 : std::min<int>(orig_max_lines, static_cast<int>(wrapped.size()));
        const int base_bh = (prefs.size == BoxSizeId::Compact) ? 58 : ((prefs.size == BoxSizeId::Large) ? 88 : 74);
        const int cursor_pad = show_advance_prompt ? 18 : 10;
        bh = std::max(base_bh, pad_y + sp_row_h + draw_lines * eff_line_h + cursor_pad);
        const int bx = (kScreenW - bw) / 2;
        const int by = kScreenH - bh - (prefs.show_quick_bar ? 15 : 0);
        const std::uint8_t bg_a =
            static_cast<std::uint8_t>(std::max(140, std::min(228, prefs.opacity_pct * 204 / 100)));

        // Single uniform translucent dark charcoal band (zero seams, zero borders)
        ui_fill(r, bx, by, bw, bh, {14, 12, 12, bg_a});
        // Signature glowing silver-white hairline across the top edge
        ui_fill(r, bx, by, bw, 1, {236, 232, 226, 215});
        ui_fill(r, bx, by + 1, bw, 1, {190, 186, 180, 90});

        const Rgba pc_fill{252, 250, 248, 255};
        const Rgba pc_out{8, 6, 6, 255};
        int text_top = by + pad_y;
        if (!speaker.empty()) {
            const int sp_sz = std::max(11, font_sz);
            st.draw_outlined(bx + pad_x, text_top - 1, speaker, pc_fill, pc_out, sp_sz, FontKind::Title);
            text_top += sp_row_h;
        }

        if (is_end_msg) {
            st.draw_outlined(bx + pad_x, text_top, "End of converted scenario.", pc_fill, pc_out,
                             font_sz, body_kind);
            st.draw_outlined(bx + pad_x, text_top + eff_line_h + 2,
                             "Press Confirm for next scene, or Back for menu.", {216, 210, 206, 255}, pc_out,
                             std::max(10, font_sz - 1), body_kind);
        } else {
            std::size_t budget = visible_chars;
            for (int i = 0; i < static_cast<int>(wrapped.size()) && i < orig_max_lines; ++i) {
                if (budget == 0)
                    break;
                const std::string &full_line = wrapped[static_cast<std::size_t>(i)];
                const int ly = text_top + i * eff_line_h;
                if (budget >= full_line.size()) {
                    budget -= full_line.size();
                    st.draw_outlined(bx + pad_x, ly, full_line, pc_fill, pc_out, font_sz, body_kind);
                } else {
                    const std::size_t snap = utf8_snap_len(full_line, budget);
                    const int clip_w = st.measure_width(full_line.substr(0, snap), font_sz, body_kind);
                    if (clip_w > 0) {
                        st.draw_outlined_clipped(bx + pad_x, ly, full_line, pc_fill, pc_out, clip_w, font_sz,
                                                 body_kind);
                    }
                    budget = 0;
                }
            }
        }
        if (show_advance_prompt) {
            // Authentic PC downward triangle ▼ centered on bottom edge
            const int ax = kScreenW / 2;
            const int ay = by + bh - 6 + static_cast<int>(std::sin(elapsed * 5.0f) * 1.1f);
            for (int row = 0; row < 4; ++row)
                ui_fill(r, ax - (4 - row), ay + row, (4 - row) * 2 + 1, 1, {218, 186, 152, 228});
        }
        return;
    }

    const int bx = (kScreenW - bw) / 2;
    const int by = kScreenH - bh - (prefs.show_quick_bar ? 15 : 4);

    const Rgba box_shadow = pal.dark_bg
                                ? Rgba{8, 8, 22, static_cast<std::uint8_t>(prefs.opacity_pct * 85 / 100)}
                                : Rgba{24, 48, 108, static_cast<std::uint8_t>(prefs.opacity_pct * 52 / 100)};
    ui_draw_double_card(r, bx, by, bw, bh, 12, pal.bg, pal.outer, pal.inner, box_shadow);
    ui_draw_ribbon_bow(r, bx + bw / 2, by, pal.outer,
                       pal.dark_bg ? Rgba{252, 244, 222, 255} : Rgba{255, 255, 255, 255});

    const bool soft_shadow = (prefs.opacity_pct <= 55);
    const Rgba txt_shadow = pal.dark_bg ? Rgba{0, 0, 0, 185} : Rgba{255, 255, 255, 195};

    if (!speaker.empty()) {
        const int sp_sz = std::max(11, font_sz);
        const int sw = std::max(84, st.measure_width(speaker, sp_sz, FontKind::Title) + 32);
        ui_fill_round_rect(r, bx + 10, by - 20, sw, 22, 10, pal.speaker_bg);
        ui_stroke_round_rect(r, bx + 10, by - 20, sw, 22, 10, pal.outer);
        ui_draw_diamond(r, bx + 22, by - 9, 3, pal.ribbon);
        st.draw(bx + 30, by - 16, speaker, prefs.color_text ? line_color : pal.speaker_text, sp_sz,
                FontKind::Title);
    }

    const int pad_x = 18;
    const int pad_y = (prefs.size == BoxSizeId::Compact) ? 10 : 12;
    if (is_end_msg) {
        st.draw_shadow(bx + pad_x, by + pad_y + 2, "End of converted scenario.", pal.text,
                       soft_shadow ? txt_shadow : Rgba{0, 0, 0, 0}, font_sz, body_kind);
        st.draw_shadow(bx + pad_x, by + pad_y + line_h + 4, "Press Confirm for next scene, or Back for menu.",
                       pal.speaker_text, soft_shadow ? txt_shadow : Rgba{0, 0, 0, 0},
                       std::max(10, font_sz - 1), body_kind);
    } else {
        // Render each full line ONCE to a single texture and clip horizontally for typewriter reveal!
        // Zero per-character TTF rasterization, zero cache thrash, zero flicker on PSP!
        const auto lines = st.wrap_px(text, bw - pad_x * 2, font_sz, body_kind);
        std::size_t budget = visible_chars;
        for (int i = 0; i < static_cast<int>(lines.size()) && i < max_lines; ++i) {
            if (budget == 0)
                break;
            const std::string &full_line = lines[static_cast<std::size_t>(i)];
            const int ly = by + pad_y + i * line_h;
            if (budget >= full_line.size()) {
                budget -= full_line.size();
                if (soft_shadow)
                    st.draw_shadow(bx + pad_x, ly, full_line, line_color, txt_shadow, font_sz, body_kind);
                else
                    st.draw(bx + pad_x, ly, full_line, line_color, font_sz, body_kind);
            } else {
                const std::size_t snap = utf8_snap_len(full_line, budget);
                const int clip_w = st.measure_width(full_line.substr(0, snap), font_sz, body_kind);
                if (clip_w > 0) {
                    if (soft_shadow) {
                        st.draw_shadow_clipped(bx + pad_x, ly, full_line, line_color, txt_shadow, clip_w,
                                               font_sz, body_kind);
                    } else {
                        st.draw_clipped(bx + pad_x, ly, full_line, line_color, clip_w, font_sz, body_kind);
                    }
                }
                budget = 0;
            }
        }
    }

    if (show_advance_prompt) {
        const float pulse = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(elapsed * 4.2f));
        const int dy = static_cast<int>(std::sin(elapsed * 4.2f) * 1.5f);
        ui_draw_diamond(r, bx + bw - 16, by + bh - 14 + dy, 4,
                        {pal.accent.r, pal.accent.g, pal.accent.b, static_cast<std::uint8_t>(pulse * 255.f)});
    }
}

void VnEngine::render(float elapsed, bool paused) {
    last_elapsed_ = elapsed;
    if (!paused)
        tick_playtime(elapsed);

    // Smooth camera pan offset
    int cam_dx = cam_to_x_, cam_dy = cam_to_y_;
    if (cam_start_ != -1.f) {
        if (cam_start_ < 0.f)
            cam_start_ = elapsed;
        const float ct = (elapsed - cam_start_) / std::max(0.05f, cam_dur_);
        if (ct >= 1.0f)
            cam_start_ = -1.f;
        else {
            const float ease = std::max(0.f, ct);
            cam_dx = cam_from_x_ + static_cast<int>((cam_to_x_ - cam_from_x_) * ease);
            cam_dy = cam_from_y_ + static_cast<int>((cam_to_y_ - cam_from_y_) * ease);
        }
    }
    float cam_zoom = cam_zoom_to_;
    if (textbox_prefs_.screen_effects && cam_zoom_start_ != -1.f) {
        if (cam_zoom_start_ < 0.f || cam_zoom_start_ == 0.f)
            cam_zoom_start_ = elapsed;
        const float zt = (elapsed - cam_zoom_start_) / std::max(0.08f, cam_zoom_dur_);
        if (zt >= 1.0f) {
            cam_zoom_start_ = -1.f;
        } else {
            const float u = std::max(0.f, std::min(1.f, zt));
            const float ease = 1.f - (1.f - u) * (1.f - u);
            cam_zoom = cam_zoom_from_ + (cam_zoom_to_ - cam_zoom_from_) * ease;
        }
    } else if (!textbox_prefs_.screen_effects) {
        cam_zoom = 1.0f;
    }
    if (textbox_prefs_.screen_effects && (cam_dx != 0 || cam_dy != 0)) {
        const float min_pan_zoom = 1.02f + std::max(std::abs(cam_dx) / 220.f, std::abs(cam_dy) / 120.f);
        cam_zoom = std::max(cam_zoom, std::min(1.32f, min_pan_zoom));
    }
    if (textbox_prefs_.screen_effects && shake_amp_ > 0) {
        if (shake_start_ < 0.f)
            shake_start_ = elapsed;
        const float st_t = (elapsed - shake_start_) / std::max(0.05f, shake_dur_);
        if (st_t >= 1.0f) {
            shake_amp_ = 0;
            shake_start_ = -1.f;
        } else {
            const float decay = 1.f - std::max(0.f, st_t);
            cam_dx += static_cast<int>(std::sin(elapsed * 62.f) * static_cast<float>(shake_amp_) * decay);
            cam_dy += static_cast<int>(std::cos(elapsed * 54.f) * static_cast<float>(shake_amp_) * decay * 0.6f);
        }
    }
    const int bg_margin = (cam_dx != 0 || cam_dy != 0) ? 16 : 0;

    // Gore Screaming Show is natively 800x600 (4:3): render centered at 362x272.
    // Non-4:3 panning/tall/wide BGs (e.g. bg000000 341x512, bg070401 512x192) use a 4:3
    // source crop instead of squashing the full canvas into 362x272!
    constexpr int kStageW = 362;
    constexpr int kStageX = (kScreenW - kStageW) / 2;
    auto draw_bg_layer = [&](SDL_Texture *tex, int tw, int th, bool is_solid, SDL_Color solid,
                             std::uint8_t alpha) {
        const int zw = static_cast<int>((kStageW + bg_margin * 2) * cam_zoom);
        const int zh = static_cast<int>((kScreenH + bg_margin * 2) * cam_zoom);
        SDL_Rect stage{kScreenW / 2 - zw / 2 + cam_dx, kScreenH / 2 - zh / 2 + cam_dy, zw, zh};
        if (!is_solid && tex != nullptr) {
            SDL_SetTextureAlphaMod(tex, alpha);
            SDL_Rect src{0, 0, tw, th};
            const SDL_Rect *src_ptr = nullptr;
            if (tw > 0 && th > 0) {
                const float asp = static_cast<float>(tw) / static_cast<float>(th);
                if (asp < 1.24f) {
                    // Tall panning BG/CG (e.g. 800x1200 -> 341x512): show clean 4:3 viewport
                    src.w = tw;
                    src.h = std::min(th, static_cast<int>(tw * 3 / 4));
                    src.x = 0;
                    src.y = 0;
                    src_ptr = &src;
                } else if (asp > 1.44f) {
                    // Wide panning BG/CG (e.g. 1600x600 -> 512x192): show centered 4:3 viewport
                    src.h = th;
                    src.w = std::min(tw, static_cast<int>(th * 4 / 3));
                    src.x = (tw - src.w) / 2;
                    src.y = 0;
                    src_ptr = &src;
                }
            }
            SDL_RenderCopy(renderer_, tex, src_ptr, &stage);
        } else {
            fill(renderer_, kStageX, 0, kStageW, kScreenH, solid.r, solid.g, solid.b, alpha);
        }
    };

    fill(renderer_, 0, 0, kScreenW, kScreenH, 0, 0, 0, 255);
    SDL_Rect stage_clip{kStageX, 0, kStageW, kScreenH};
    SDL_RenderSetClipRect(renderer_, &stage_clip);

    if (bg_fade_active_) {
        const float eff_dur = std::max(0.08f, bg_fade_dur_);
        if (bg_fade_start_ < 0.f)
            bg_fade_start_ = elapsed;
        const float raw_t = (elapsed - bg_fade_start_) / eff_dur;
        if (raw_t >= 1.0f) {
            clear_prev_bg();
            if (!blackout_)
                draw_bg_layer(bg_texture_, bg_tex_w_, bg_tex_h_, bg_is_solid_, bg_solid_, 255);
        } else {
            const float c = std::max(0.f, std::min(1.f, raw_t));
            const float e = c * c * (3.f - 2.f * c); // smoothstep crossfade
            if (!blackout_) {
                draw_bg_layer(prev_bg_texture_, prev_bg_tex_w_, prev_bg_tex_h_, prev_bg_is_solid_,
                              prev_bg_solid_, static_cast<std::uint8_t>((1.f - e) * 255.f));
                draw_bg_layer(bg_texture_, bg_tex_w_, bg_tex_h_, bg_is_solid_, bg_solid_,
                              static_cast<std::uint8_t>(e * 255.f));
            } else {
                draw_bg_layer(prev_bg_texture_, prev_bg_tex_w_, prev_bg_tex_h_, prev_bg_is_solid_,
                              prev_bg_solid_, static_cast<std::uint8_t>((1.f - e) * 255.f));
            }
        }
    } else if (!blackout_) {
        draw_bg_layer(bg_texture_, bg_tex_w_, bg_tex_h_, bg_is_solid_, bg_solid_, 255);
    }

    if (!blackout_ && !bg_is_solid_) {
        // Count active sprites and check if multiple characters share x=0 (stacked at center).
        int active_count = 0;
        bool all_centered = true;
        for (const CharSlot &s : chars_) {
            if (s.texture == nullptr)
                continue;
            ++active_count;
            if (std::abs(s.x) > 20)
                all_centered = false;
        }
        int visible_idx = 0;
        const float char_fade_dur = 0.24f * effects_speed_mul(textbox_prefs_.effects_speed);
        for (std::size_t i = 0; i < chars_.size();) {
            CharSlot &slot = chars_[i];
            if (slot.texture == nullptr) {
                ++i;
                continue;
            }
            std::uint8_t alpha = 255;
            if (textbox_prefs_.screen_effects && slot.fade_start != -1.f) {
                if (slot.fade_start < 0.f)
                    slot.fade_start = elapsed;
                const float ct = (elapsed - slot.fade_start) / std::max(0.06f, char_fade_dur);
                if (ct < 1.f)
                    alpha = static_cast<std::uint8_t>(std::max(0.f, ct) * 255.f);
            }
            if (slot.move_start != -1.f) {
                if (slot.move_start < 0.f)
                    slot.move_start = elapsed;
                const float mt = (elapsed - slot.move_start) / std::max(0.05f, slot.move_dur);
                if (mt >= 1.0f) {
                    slot.x = slot.move_to_x;
                    slot.y = slot.move_to_y;
                    slot.move_start = -1.f;
                    if (slot.leaving) {
                        SDL_DestroyTexture(slot.texture);
                        chars_.erase(chars_.begin() + static_cast<std::ptrdiff_t>(i));
                        continue;
                    }
                } else {
                    const float e = std::max(0.f, mt);
                    slot.x = slot.move_from_x + static_cast<int>((slot.move_to_x - slot.move_from_x) * e);
                    slot.y = slot.move_from_y + static_cast<int>((slot.move_to_y - slot.move_from_y) * e);
                    if (slot.leaving)
                        alpha = static_cast<std::uint8_t>((1.f - e) * 255.f);
                }
            }
            SDL_SetTextureAlphaMod(slot.texture, alpha);
            int cx = kScreenW / 2;
            if (active_count >= 2 && all_centered) {
                // Auto-distribute simultaneous sprites cleanly inside the 4:3 (362px) stage!
                if (active_count == 2) {
                    cx = (visible_idx == 0) ? 176 : 304;
                } else {
                    const int span = 228;
                    cx = (kScreenW - span) / 2 + (span * visible_idx) / std::max(1, active_count - 1);
                }
            } else {
                // Softly scale & clamp PC 800px offsets inside the 4:3 stage.
                const int clamped_x = std::max(-320, std::min(320, slot.x));
                cx = kScreenW / 2 + (clamped_x * 110) / 320;
            }
            if (active_count >= 2) {
                cx = std::max(118, std::min(kScreenW - 118, cx));
            }
            cx += cam_dx / 2;
            const int dst_y = kScreenH - slot.h + slot.bottom_pad + slot.y * kScreenH / 600 + cam_dy / 2;
            SDL_Rect dst{cx - slot.w / 2, dst_y, slot.w, slot.h};
            SDL_RenderCopy(renderer_, slot.texture, nullptr, &dst);
            ++visible_idx;
            ++i;
        }
    }

    // Subtle @Tone atmosphere veil (clipped to 4:3 stage)
    if (tone_type_ == "monochrome") {
        fill(renderer_, kStageX, 0, kStageW, kScreenH, 40, 44, 52, 86);
    } else if (tone_type_ == "sepia") {
        fill(renderer_, kStageX, 0, kStageW, kScreenH, 112, 76, 36, 72);
    } else if (tone_type_ == "negative" || tone_type_ == "mono_negative") {
        fill(renderer_, kStageX, 0, kStageW, kScreenH, 22, 18, 56, 108);
    }

    if (flash_active_) {
        if (flash_start_ < 0.f)
            flash_start_ = elapsed;
        const float ft = (elapsed - flash_start_) / std::max(0.05f, flash_dur_);
        if (ft >= 1.0f)
            flash_active_ = false;
        else {
            const std::uint8_t fa = static_cast<std::uint8_t>((1.0f - std::max(0.f, ft)) * 220.f);
            fill(renderer_, kStageX, 0, kStageW, kScreenH, flash_color_.r, flash_color_.g, flash_color_.b, fa);
        }
    }

    if (trans_active_) {
        if (!textbox_prefs_.screen_effects || skip_mode_) {
            trans_active_ = false;
        } else {
            if (trans_start_ < 0.f)
                trans_start_ = elapsed;
            const float tt = (elapsed - trans_start_) / std::max(0.12f, trans_dur_);
            if (tt >= 1.0f) {
                trans_active_ = false;
            } else {
                const float p = std::max(0.f, std::min(1.f, tt));
                const float env = 1.0f - std::abs(p * 2.0f - 1.0f);
                const std::uint8_t ma = static_cast<std::uint8_t>(env * 230.f);
                if (trans_kind_ == "fade") {
                    fill(renderer_, kStageX, 0, kStageW, kScreenH, 0, 0, 0, ma);
                } else if (trans_kind_ == "eyelid") {
                    const int lid = static_cast<int>(env * (kScreenH / 2 + 8));
                    fill(renderer_, kStageX, 0, kStageW, lid, 0, 0, 0, 245);
                    fill(renderer_, kStageX, kScreenH - lid, kStageW, lid, 0, 0, 0, 245);
                } else if (trans_kind_ == "slide_u" || trans_kind_ == "slide_d") {
                    const int h = static_cast<int>(env * kScreenH);
                    const int y0 = (trans_kind_ == "slide_d") ? 0 : (kScreenH - h);
                    fill(renderer_, kStageX, y0, kStageW, h, 0, 0, 0, 230);
                } else if (trans_kind_ == "slide_l" || trans_kind_ == "slide_r") {
                    const int w = static_cast<int>(env * kStageW);
                    const int x0 = (trans_kind_ == "slide_r") ? kStageX : (kStageX + kStageW - w);
                    fill(renderer_, x0, 0, w, kScreenH, 0, 0, 0, 230);
                } else {
                    // GU-aligned 32x18 streaming mosaic/noise mask (1 draw call instead of 46 rects!)
                    constexpr int kMW = 32, kMH = 18;
                    static std::uint8_t s_mos_thr[kMW * kMH];
                    static bool s_mos_init = false;
                    if (!s_mos_init) {
                        std::uint32_t h = 0x51F73Au;
                        for (int idx = 0; idx < kMW * kMH; ++idx) {
                            h ^= h << 13;
                            h ^= h >> 17;
                            h ^= h << 5;
                            s_mos_thr[idx] = static_cast<std::uint8_t>(h & 0xFFu);
                        }
                        s_mos_init = true;
                    }
                    if (g_clown_mos_tex != nullptr && g_clown_mos_ren != renderer_) {
                        SDL_DestroyTexture(g_clown_mos_tex);
                        g_clown_mos_tex = nullptr;
                    }
                    if (g_clown_mos_tex == nullptr) {
                        g_clown_mos_tex = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888,
                                                            SDL_TEXTUREACCESS_STREAMING, kMW, kMH);
                        if (g_clown_mos_tex != nullptr) {
                            SDL_SetTextureBlendMode(g_clown_mos_tex, SDL_BLENDMODE_BLEND);
                            SDL_SetTextureScaleMode(g_clown_mos_tex, SDL_ScaleModeNearest);
                            g_clown_mos_ren = renderer_;
                        }
                    }
                    if (g_clown_mos_tex != nullptr) {
                        void *pixels = nullptr;
                        int pitch = 0;
                        if (SDL_LockTexture(g_clown_mos_tex, nullptr, &pixels, &pitch) == 0) {
                            const float thresh = (1.0f - env) * 1.15f;
                            for (int my = 0; my < kMH; ++my) {
                                auto *row = reinterpret_cast<std::uint32_t *>(
                                    static_cast<std::uint8_t *>(pixels) + my * pitch);
                                for (int mx = 0; mx < kMW; ++mx) {
                                    const float cell = static_cast<float>(s_mos_thr[my * kMW + mx]) / 255.f;
                                    const float af = std::max(0.f, std::min(1.f, (cell - thresh + 0.25f) * 4.0f));
                                    const std::uint8_t a = static_cast<std::uint8_t>(af * static_cast<float>(ma));
                                    row[mx] = (static_cast<std::uint32_t>(a) << 24) | 0x000C080Au;
                                }
                            }
                            SDL_UnlockTexture(g_clown_mos_tex);
                        }
                        SDL_Rect dst{kStageX, 0, kStageW, kScreenH};
                        SDL_RenderCopy(renderer_, g_clown_mos_tex, nullptr, &dst);
                    }
                }
            }
        }
    }

    SDL_RenderSetClipRect(renderer_, nullptr);

    if (backlog_open_) {
        render_backlog();
        return;
    }

    if (choosing_) {
        render_choices(elapsed);
        return;
    }

    // Timed visual beat pause (OP_WAIT from System-nnn DRAW frames)
    if (wait_active_) {
        if (wait_start_ < 0.f)
            wait_start_ = elapsed;
        if (!paused && (elapsed - wait_start_ >= wait_dur_ || skip_mode_)) {
            wait_active_ = false;
            wait_start_ = -1.f;
            run_until_pause();
        } else {
            return;
        }
    }

    // Fast-forward Skip Mode stepping (frozen when paused)
    if (!paused && skip_mode_ && waiting_ && !choosing_ && !backlog_open_) {
        if (elapsed - last_skip_step_ >= 0.06f) {
            last_skip_step_ = elapsed;
            waiting_ = false;
            run_until_pause();
        }
    }

    if (ui_hidden_)
        return;

    // Typewriter reveal (optionally synced to live voice line duration) & Auto Mode progression
    std::size_t vis_chars = line_.size();
    float cps = text_speed_cps(textbox_prefs_.text_speed);
    if (textbox_prefs_.voice_sync && last_voice_dur_sec_ > 0.25f && !line_.empty() && cps > 0.f &&
        !skip_mode_) {
        cps = std::max(14.f, static_cast<float>(line_.size()) / (last_voice_dur_sec_ * 0.90f));
    }
    const bool in_transition = (bg_fade_active_ || trans_active_);
    if (!paused && !in_transition && waiting_ && !line_fully_shown_ && cps > 0.f) {
        if (line_start_elapsed_ < 0.f)
            line_start_elapsed_ = elapsed;
        const float dt = std::max(0.f, elapsed - line_start_elapsed_);
        const std::size_t calc = std::max<std::size_t>(1u, static_cast<std::size_t>(dt * cps));
        if (calc >= line_.size()) {
            line_fully_shown_ = true;
            line_done_elapsed_ = elapsed;
        } else {
            vis_chars = calc;
        }
    } else if (!paused && !in_transition && waiting_ && line_fully_shown_ && line_done_elapsed_ < 0.f) {
        line_done_elapsed_ = elapsed;
    }

    // Auto Mode: always works when toggled with START (even if Settings auto_speed is 0/default -> 2.6s),
    // and waits for active voice lines to finish before starting the reading pause!
    const float raw_auto = auto_mode_delay_sec(textbox_prefs_.auto_speed);
    const float auto_delay = auto_mode_ ? (raw_auto > 0.f ? raw_auto : 2.6f) : raw_auto;
    if (!paused && !in_transition && auto_mode_ && auto_delay > 0.f && waiting_ && line_fully_shown_ && !choosing_ &&
        !backlog_open_) {
        if (textbox_prefs_.auto_wait_voice && is_voice_playing()) {
            // Keep resetting the post-voice pause clock until the voice line finishes speaking.
            line_done_elapsed_ = elapsed;
        } else if (elapsed - line_done_elapsed_ >= auto_delay) {
            waiting_ = false;
            run_until_pause();
            // Prevent 1-frame flash of the new line using the previous line's vis_chars.
            vis_chars = line_fully_shown_ ? line_.size() : 0u;
            if (++lines_since_autosave_ >= 25) {
                lines_since_autosave_ = 0;
                save_progress();
            }
        }
    }

    const UiTheme &theme = (active_theme_ != nullptr)
                               ? *active_theme_
                               : get_theme(light_theme_ ? ThemeId::SoraSky8Bit : ThemeId::NightRabbit);
    if (!in_transition) {
        draw_styled_textbox(renderer_, theme, textbox_prefs_, speaker_, line_, elapsed,
                            waiting_ && line_fully_shown_, ended_, vis_chars);
        render_quick_bar(theme);
    }

    // Top-right translucent status pill (scenario + Auto/Skip + Log)
    SoftText &st = soft_text();
    if (textbox_prefs_.show_status_pill) {
        const TextBoxPalette pal = resolve_textbox_palette(theme, textbox_prefs_);
        const Rgba pill_bg = pal.dark_bg ? Rgba{18, 14, 10, 210} : Rgba{252, 253, 255, 206};
        const Rgba pill_out = pal.dark_bg ? Rgba{218, 176, 86, 185} : Rgba{120, 158, 224, 180};
        const Rgba muted_c = pal.dark_bg ? Rgba{236, 218, 178, 255} : Rgba{94, 110, 148, 255};
        const bool show_auto = (auto_mode_ && auto_delay > 0.f);
        const int pw = (show_auto || skip_mode_) ? 166 : 124;
        ui_fill_round_rect(renderer_, kScreenW - pw - 10, 6, pw, 18, 9, pill_bg);
        ui_stroke_round_rect(renderer_, kScreenW - pw - 10, 6, pw, 18, 9, pill_out);
        std::string pill_sc = current_scenario_;
        if (pill_sc.size() > 10u)
            pill_sc = pill_sc.substr(0, 9u) + "..";
        st.draw(kScreenW - pw, 9, pill_sc, muted_c, 10, FontKind::Body);
        if (skip_mode_)
            st.draw(kScreenW - 88, 9, "Skip", pal.accent, 10, FontKind::Body);
        else if (show_auto)
            st.draw(kScreenW - 88, 9, "Auto", pal.accent, 10, FontKind::Body);
        st.draw(kScreenW - 50, 9, "Log", pal.accent, 10, FontKind::Body);
    }

    // Soft floating toast notification (Q.Save / Q.Load / Rollback / Skip stop)
    if (!toast_msg_.empty() && elapsed < toast_until_) {
        const int tw = std::max(108, st.measure_width(toast_msg_, 10, FontKind::Body) + 26);
        ui_fill_round_rect(renderer_, 14, 8, tw, 20, 10, {36, 136, 102, 228});
        st.draw_center(14 + tw / 2, 11, toast_msg_, {255, 255, 255, 255}, 10, FontKind::Body);
    }
}

} // namespace lr
