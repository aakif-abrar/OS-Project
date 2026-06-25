#include "ui.h"
#include "signal_handler.h"
#include "reporting.h"
#include <SFML/Graphics.h>
#include <SFML/Window.h>

#define WINDOW_WIDTH   1024
#define WINDOW_HEIGHT  768
#define FONT_PATH1     "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
#define FONT_PATH2     "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"
#define FONT_PATH3     "/usr/share/fonts/TTF/DejaVuSans.ttf"

/* UI colors */
static const sfColor COLOR_BG        = { 18,  22,  28,  255};
static const sfColor COLOR_PANEL     = { 30,  35,  44,  255};
static const sfColor COLOR_HEADER    = { 22,  33,  62,  255};
static const sfColor COLOR_ACCENT    = { 41,  128, 185, 255};
static const sfColor COLOR_GREEN     = { 46,  204, 113, 255};
static const sfColor COLOR_RED       = { 231, 76,  60,  255};
static const sfColor COLOR_ORANGE    = { 243, 156, 18,  255};
static const sfColor COLOR_WHITE     = { 236, 240, 241, 255};
static const sfColor COLOR_TEXT_DIM  = { 149, 165, 166, 255};
static const sfColor COLOR_BUTTON    = { 52,  73,  94,  255};
static const sfColor COLOR_BUTTON_HOVER = { 41, 128, 185, 255};
static const sfColor COLOR_INPUT_BG  = { 44,  54,  64,  255};
static const sfColor COLOR_ROW_EVEN  = { 38,  44,  54,  255};
static const sfColor COLOR_ROW_ODD   = { 44,  50,  60,  255};

/* UI state */
typedef struct {
    sfRenderWindow *window;
    sfFont         *font;
    SharedData     *shared;

    /* User input */
    char     input_name[MAX_USERNAME_LEN];
    int      input_name_len;
    int      input_active;

    /* Selection */
    int      selected_resource;

    /* Alert */
    float    alert_timer;

    /* Scroll for log */
    int      log_scroll;
} UIState;

/* Helper: load font with fallback paths */
static sfFont* load_font(void) {
    sfFont *f = sfFont_createFromFile(FONT_PATH1);
    if (!f) f = sfFont_createFromFile(FONT_PATH2);
    if (!f) f = sfFont_createFromFile(FONT_PATH3);
    return f;
}

/* Draw a rounded rectangle using sfRectangleShape */
static void draw_rounded_rect(sfRenderWindow *win, sfVector2f pos,
                              sfVector2f size, sfColor color, float radius) {
    sfRectangleShape *rect = sfRectangleShape_create();
    sfRectangleShape_setPosition(rect, pos);
    sfRectangleShape_setSize(rect, size);
    sfRectangleShape_setFillColor(rect, color);
    sfRectangleShape_setOutlineThickness(rect, 0);
    (void)radius; /* CSFML doesn't support corner radius natively */
    sfRenderWindow_drawRectangleShape(win, rect, NULL);
    sfRectangleShape_destroy(rect);
}

/* Draw text */
static void draw_text(sfRenderWindow *win, sfFont *font, const char *str,
                      float x, float y, unsigned int size, sfColor color) {
    sfText *text = sfText_create();
    sfText_setString(text, str);
    sfText_setFont(text, font);
    sfText_setCharacterSize(text, size);
    sfText_setFillColor(text, color);
    sfText_setPosition(text, (sfVector2f){x, y});
    sfRenderWindow_drawText(win, text, NULL);
    sfText_destroy(text);
}

/* Check if point is inside rectangle */
static int point_in_rect(int px, int py, float rx, float ry, float rw, float rh) {
    return (px >= rx && px <= rx + rw && py >= ry && py <= ry + rh);
}

/* Get resource type string */
static const char* get_type_str(ResourceType t) {
    switch (t) {
        case TYPE_PROJECTOR:     return "Projector";
        case TYPE_PC_SET:        return "PC Set";
        case TYPE_LAB_EQUIPMENT: return "Lab Equipment";
        case TYPE_ATTENDANCE:    return "Attendance Sys";
        case TYPE_AUDIO:         return "Audio System";
        default:                 return "Unknown";
    }
}

/* Get location type string */
static const char* get_loc_type_str(LocationType lt) {
    switch (lt) {
        case LOC_CLASSROOM:    return "Classroom";
        case LOC_LABORATORY:   return "Laboratory";
        case LOC_SEMINAR_HALL: return "Seminar Hall";
        default:               return "Unknown";
    }
}

/* Draw the resource panel */
static void draw_resource_panel(sfRenderWindow *win, sfFont *font,
                                SharedData *sd, int selected) {
    float panel_x = 10, panel_y = 70, panel_w = 620, panel_h = 490;

    /* Panel background */
    draw_rounded_rect(win, (sfVector2f){panel_x, panel_y},
                      (sfVector2f){panel_w, panel_h}, COLOR_PANEL, 8);

    /* Title */
    draw_text(win, font, "Resources", panel_x + 10, panel_y + 8, 18, COLOR_ACCENT);

    /* Column headers */
    draw_text(win, font, "ID",        panel_x + 10,  panel_y + 36, 13, COLOR_TEXT_DIM);
    draw_text(win, font, "Name",      panel_x + 50,  panel_y + 36, 13, COLOR_TEXT_DIM);
    draw_text(win, font, "Location",  panel_x + 280, panel_y + 36, 13, COLOR_TEXT_DIM);
    draw_text(win, font, "Type",      panel_x + 420, panel_y + 36, 13, COLOR_TEXT_DIM);
    draw_text(win, font, "Status",    panel_x + 530, panel_y + 36, 13, COLOR_TEXT_DIM);

    /* Divider line */
    sfRectangleShape *div = sfRectangleShape_create();
    sfRectangleShape_setPosition(div, (sfVector2f){panel_x + 5, panel_y + 52});
    sfRectangleShape_setSize(div, (sfVector2f){panel_w - 10, 1});
    sfRectangleShape_setFillColor(div, COLOR_TEXT_DIM);
    sfRenderWindow_drawRectangleShape(win, div, NULL);
    sfRectangleShape_destroy(div);

    /* Resource rows */
    float row_h = 22;
    float start_y = panel_y + 56;
    int visible = (int)((panel_h - 60) / row_h);
    if (visible > sd->total_resources) visible = sd->total_resources;

    for (int i = 0; i < visible; i++) {
        float ry = start_y + i * row_h;
        Resource *r = &sd->resources[i];

        /* Row highlight */
        sfColor row_bg = (i == selected) ? COLOR_ACCENT :
                         (i % 2 == 0) ? COLOR_ROW_EVEN : COLOR_ROW_ODD;
        draw_rounded_rect(win, (sfVector2f){panel_x + 5, ry},
                          (sfVector2f){panel_w - 10, row_h - 1}, row_bg, 3);

        /* Status circle */
        sfCircleShape *circle = sfCircleShape_create();
        sfCircleShape_setRadius(circle, 6);
        sfCircleShape_setPosition(circle, (sfVector2f){panel_x + 14, ry + 5});
        sfCircleShape_setFillColor(circle,
            r->status == STATUS_AVAILABLE ? COLOR_GREEN : COLOR_RED);
        sfRenderWindow_drawCircleShape(win, circle, NULL);
        sfCircleShape_destroy(circle);

        /* Text fields */
        char id_str[8];
        snprintf(id_str, sizeof(id_str), "%d", r->id);
        draw_text(win, font, id_str,                    panel_x + 28,  ry + 2, 12,
                  (i == selected) ? COLOR_WHITE : COLOR_WHITE);
        draw_text(win, font, r->name,                   panel_x + 50,  ry + 2, 12,
                  (i == selected) ? COLOR_WHITE : COLOR_WHITE);
        draw_text(win, font, r->location,               panel_x + 280, ry + 2, 12,
                  (i == selected) ? COLOR_WHITE : COLOR_TEXT_DIM);
        draw_text(win, font, get_type_str(r->type),     panel_x + 420, ry + 2, 12,
                  (i == selected) ? COLOR_WHITE : COLOR_TEXT_DIM);

        const char *stat = (r->status == STATUS_AVAILABLE) ? "AVAILABLE" : "BOOKED";
        sfColor sc = (r->status == STATUS_AVAILABLE) ? COLOR_GREEN : COLOR_RED;
        draw_text(win, font, stat, panel_x + 530, ry + 2, 12, sc);
    }
}

/* Draw the control panel */
static void draw_control_panel(sfRenderWindow *win, sfFont *font,
                               UIState *st, SharedData *sd) {
    float px = 640, py = 70, pw = 374, ph = 490;

    /* Panel background */
    draw_rounded_rect(win, (sfVector2f){px, py},
                      (sfVector2f){pw, ph}, COLOR_PANEL, 8);

    draw_text(win, font, "Controls", px + 10, py + 8, 18, COLOR_ACCENT);

    /* Username input */
    draw_text(win, font, "User Name:", px + 15, py + 45, 14, COLOR_WHITE);
    sfColor input_bg = st->input_active ? COLOR_ACCENT : COLOR_INPUT_BG;
    draw_rounded_rect(win, (sfVector2f){px + 15, py + 65},
                      (sfVector2f){pw - 30, 30}, input_bg, 4);
    draw_text(win, font, st->input_name,
              px + 20, py + 70, 16, COLOR_WHITE);
    if (st->input_active) {
        /* Blinking cursor */
        float cursor_x = px + 22 + sfText_getWidth(
            sfText_create() /* simplified; approximate */ ) + 1;
        /* We'll approximate cursor position */
        char cursor_str[2] = "|";
        draw_text(win, font, cursor_str, px + 20 + st->input_name_len * 9,
                  py + 70, 16, COLOR_WHITE);
    }

    /* Selected resource info */
    draw_text(win, font, "Selected Resource:", px + 15, py + 115, 14, COLOR_WHITE);
    if (st->selected_resource >= 0 &&
        st->selected_resource < sd->total_resources) {
        Resource *r = &sd->resources[st->selected_resource];
        char info[128];
        snprintf(info, sizeof(info), "[%d] %s", r->id, r->name);
        draw_text(win, font, info, px + 15, py + 135, 14, COLOR_ACCENT);
        snprintf(info, sizeof(info), "Location: %s", r->location);
        draw_text(win, font, info, px + 15, py + 155, 13, COLOR_TEXT_DIM);
        snprintf(info, sizeof(info), "Type: %s", get_type_str(r->type));
        draw_text(win, font, info, px + 15, py + 172, 13, COLOR_TEXT_DIM);
        const char *stat = (r->status == STATUS_AVAILABLE) ? "AVAILABLE" : "BOOKED";
        sfColor sc = (r->status == STATUS_AVAILABLE) ? COLOR_GREEN : COLOR_RED;
        draw_text(win, font, stat, px + 15, py + 189, 14, sc);
        if (r->status == STATUS_BOOKED) {
            char buf[64];
            snprintf(buf, sizeof(buf), "Booked by: %s", r->booked_by);
            draw_text(win, font, buf, px + 15, py + 206, 12, COLOR_ORANGE);
        }
    } else {
        draw_text(win, font, "Click a resource on the left",
                  px + 15, py + 135, 13, COLOR_TEXT_DIM);
    }

    /* Buttons */
    float btn_y = py + 260, btn_w = pw - 40, btn_h = 38;

    /* Book button */
    sfColor btn_col = COLOR_BUTTON;
    draw_rounded_rect(win, (sfVector2f){px + 20, btn_y},
                      (sfVector2f){btn_w, btn_h}, COLOR_GREEN, 4);
    draw_text(win, font, "BOOK RESOURCE", px + 20 + btn_w/2 - 60, btn_y + 8,
              16, COLOR_WHITE);

    /* Release button */
    btn_y += 50;
    draw_rounded_rect(win, (sfVector2f){px + 20, btn_y},
                      (sfVector2f){btn_w, btn_h}, COLOR_ORANGE, 4);
    draw_text(win, font, "RELEASE RESOURCE", px + 20 + btn_w/2 - 68, btn_y + 8,
              16, COLOR_WHITE);

    /* Report button */
    btn_y += 50;
    draw_rounded_rect(win, (sfVector2f){px + 20, btn_y},
                      (sfVector2f){btn_w, btn_h}, COLOR_ACCENT, 4);
    draw_text(win, font, "GENERATE REPORT", px + 20 + btn_w/2 - 65, btn_y + 8,
              16, COLOR_WHITE);

    /* Summary */
    btn_y += 60;
    char summary[256];
    reporting_get_summary(sd, summary, sizeof(summary));
    draw_text(win, font, summary, px + 15, btn_y, 11, COLOR_TEXT_DIM);
}

/* Draw log panel */
static void draw_log_panel(sfRenderWindow *win, sfFont *font, SharedData *sd) {
    float lx = 10, ly = 590, lw = 1004, lh = 168;

    draw_rounded_rect(win, (sfVector2f){lx, ly},
                      (sfVector2f){lw, lh}, COLOR_PANEL, 8);
    draw_text(win, font, "Activity Log", lx + 10, ly + 6, 16, COLOR_ACCENT);

    /* Divider */
    sfRectangleShape *div = sfRectangleShape_create();
    sfRectangleShape_setPosition(div, (sfVector2f){lx + 5, ly + 26});
    sfRectangleShape_setSize(div, (sfVector2f){lw - 10, 1});
    sfRectangleShape_setFillColor(div, COLOR_TEXT_DIM);
    sfRenderWindow_drawRectangleShape(win, div, NULL);
    sfRectangleShape_destroy(div);

    /* Log lines */
    char log_lines[20][MAX_LOG_LINE_LEN];
    int count;
    pthread_mutex_lock(&sd->log_buffer.log_mutex);
    log_buffer_get_recent(&sd->log_buffer, log_lines, 15, &count);
    pthread_mutex_unlock(&sd->log_buffer.log_mutex);

    for (int i = 0; i < count; i++) {
        draw_text(win, font, log_lines[i], lx + 12, ly + 32 + i * 18,
                  11, COLOR_TEXT_DIM);
    }
}

/* Draw alert indicator */
static void draw_alert(sfRenderWindow *win, sfFont *font, float timer) {
    if (timer <= 0) return;

    /* Flashing red circle */
    int flash = ((int)(timer * 10)) % 2;
    sfColor col = flash ? COLOR_RED : (sfColor){100, 30, 20, 255};

    sfCircleShape *circle = sfCircleShape_create();
    sfCircleShape_setRadius(circle, 10);
    sfCircleShape_setPosition(circle, (sfVector2f){WINDOW_WIDTH - 120, 15});
    sfCircleShape_setFillColor(circle, col);
    sfRenderWindow_drawCircleShape(win, circle, NULL);
    sfCircleShape_destroy(circle);

    draw_text(win, font, "ALERT: Conflict Detected!",
              WINDOW_WIDTH - 280, 12, 14, COLOR_RED);
}

/* Draw header */
static void draw_header(sfRenderWindow *win, sfFont *font, SharedData *sd) {
    draw_rounded_rect(win, (sfVector2f){0, 0},
                      (sfVector2f){WINDOW_WIDTH, 60}, COLOR_HEADER, 0);
    draw_text(win, font, "Smart Classroom Resource Manager",
              20, 12, 22, COLOR_WHITE);

    char stats[128];
    pthread_mutex_lock(&sd->resource_mutex);
    int booked = 0;
    for (int i = 0; i < sd->total_resources; i++)
        if (sd->resources[i].status == STATUS_BOOKED) booked++;
    snprintf(stats, sizeof(stats), "Booked: %d/%d | Conflicts: %d",
             booked, sd->total_resources, sd->total_conflicts);
    pthread_mutex_unlock(&sd->resource_mutex);
    draw_text(win, font, stats, 20, 38, 12, COLOR_TEXT_DIM);
}

/* Button click areas (for detection) */
static int book_btn_hit(int mx, int my) {
    return point_in_rect(mx, my, 660, 330, 334, 38);
}
static int release_btn_hit(int mx, int my) {
    return point_in_rect(mx, my, 660, 380, 334, 38);
}
static int report_btn_hit(int mx, int my) {
    return point_in_rect(mx, my, 660, 430, 334, 38);
}
static int name_input_hit(int mx, int my) {
    return point_in_rect(mx, my, 655, 135, 344, 30);
}
static int resource_row_hit(int mx, int my, int *out_idx) {
    float panel_x = 10, panel_y = 70;
    float start_y = panel_y + 56;
    float row_h = 22;
    for (int i = 0; i < MAX_RESOURCES; i++) {
        float ry = start_y + i * row_h;
        if (point_in_rect(mx, my, panel_x + 5, ry, 610, row_h - 1)) {
            *out_idx = i;
            return 1;
        }
    }
    return 0;
}

/* Submit a request to the resource manager */
static void submit_request(SharedData *sd, RequestType type,
                           int res_id, const char *user) {
    Request req;
    memset(&req, 0, sizeof(req));
    req.type = type;
    req.resource_id = res_id;
    strncpy(req.user_name, user, MAX_USERNAME_LEN - 1);
    req.status = 0;

    request_queue_push(&sd->request_queue, &req);
}

/* UI thread main */
void* ui_thread(void *arg) {
    SharedData *sd = (SharedData*) arg;
    UIState st;
    memset(&st, 0, sizeof(st));
    st.shared = sd;
    st.selected_resource = -1;
    st.alert_timer = 0;
    st.log_scroll = 0;
    st.input_name_len = 0;
    st.input_active = 0;
    memset(st.input_name, 0, MAX_USERNAME_LEN);

    /* Create window */
    sfVideoMode mode = {WINDOW_WIDTH, WINDOW_HEIGHT, 32};
    st.window = sfRenderWindow_create(mode,
        "Smart Classroom Resource Manager",
        sfTitlebar | sfClose, NULL);
    if (!st.window) {
        fprintf(stderr, "Failed to create SFML window\n");
        return NULL;
    }
    sfRenderWindow_setFramerateLimit(st.window, 30);

    /* Load font */
    st.font = load_font();
    if (!st.font) {
        fprintf(stderr, "Warning: Could not load font. Text may not display.\n");
    }

    printf("[UI Thread] Started. Window opened.\n");

    /* Main loop */
    while (sfRenderWindow_isOpen(st.window) && sd->running) {
        sfEvent event;

        /* Handle events */
        while (sfRenderWindow_pollEvent(st.window, &event)) {
            switch (event.type) {
                case sfEvtClosed:
                    sd->running = 0;
                    sfRenderWindow_close(st.window);
                    break;

                case sfEvtMouseButtonPressed: {
                    int mx = event.mouseButton.x;
                    int my = event.mouseButton.y;

                    /* Check resource row click */
                    int ridx;
                    if (resource_row_hit(mx, my, &ridx)) {
                        st.selected_resource = ridx;
                    }

                    /* Check name input click */
                    if (name_input_hit(mx, my)) {
                        st.input_active = 1;
                    } else {
                        st.input_active = 0;
                    }

                    /* Book button */
                    if (book_btn_hit(mx, my)) {
                        if (st.selected_resource >= 0 && st.input_name_len > 0) {
                            submit_request(sd, REQ_BOOK,
                                           st.selected_resource, st.input_name);
                            printf("[UI] Book request sent for resource %d by %s\n",
                                   st.selected_resource, st.input_name);
                        }
                    }

                    /* Release button */
                    if (release_btn_hit(mx, my)) {
                        if (st.selected_resource >= 0 && st.input_name_len > 0) {
                            submit_request(sd, REQ_RELEASE,
                                           st.selected_resource, st.input_name);
                            printf("[UI] Release request sent for resource %d by %s\n",
                                   st.selected_resource, st.input_name);
                        }
                    }

                    /* Report button */
                    if (report_btn_hit(mx, my)) {
                        submit_request(sd, REQ_REPORT, 0, "system");
                        printf("[UI] Report generation requested\n");
                    }
                    break;
                }

                case sfEvtKeyPressed: {
                    if (st.input_active) {
                        if (event.key.code == sfKeyBackspace) {
                            if (st.input_name_len > 0) {
                                st.input_name[--st.input_name_len] = '\0';
                            }
                        } else if (event.key.code == sfKeyReturn) {
                            st.input_active = 0;
                        }
                    }
                    break;
                }

                case sfEvtTextEntered: {
                    if (st.input_active && event.text.unicode >= 32 &&
                        event.text.unicode < 127 &&
                        st.input_name_len < MAX_USERNAME_LEN - 1) {
                        st.input_name[st.input_name_len++] = (char)event.text.unicode;
                        st.input_name[st.input_name_len] = '\0';
                    }
                    break;
                }

                default:
                    break;
            }
        }

        /* Check alert flag from signal handler */
        if (g_alert_flag) {
            g_alert_flag = 0;
            st.alert_timer = 3.0f;  /* Show alert for 3 seconds */
        }

        /* Update alert timer */
        if (st.alert_timer > 0) {
            st.alert_timer -= 1.0f / 30.0f;
            if (st.alert_timer < 0) st.alert_timer = 0;
        }

        /* Render */
        sfRenderWindow_clear(st.window, COLOR_BG);

        draw_header(st.window, st.font, sd);
        draw_resource_panel(st.window, st.font, sd, st.selected_resource);
        draw_control_panel(st.window, st.font, &st, sd);
        draw_log_panel(st.window, st.font, sd);
        draw_alert(st.window, st.font, st.alert_timer);

        sfRenderWindow_display(st.window);
    }

    sd->running = 0;
    if (st.font) sfFont_destroy(st.font);
    sfRenderWindow_destroy(st.window);
    printf("[UI Thread] Shutting down.\n");
    return NULL;
}