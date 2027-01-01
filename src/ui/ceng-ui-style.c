#include "ceng-ui-style.h"

#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <float.h>

static char *trim(char *text)
{
    while (isspace((unsigned char)*text)) {
        ++text;
    }

    char *end = text + strlen(text);

    while (end > text && isspace((unsigned char)end[-1])){
        --end;
    }

    *end = '\0';
    return text;
}

static int hex_digit(char c)
{
    //converting a hexadecimal character into an integer :P
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool parse_color(const char *text, CengUIColor *color)
{
    if (strlen(text) != 7 || text[0] != '#'){
        return false; // no color hex
    }

    int digits[6];

    for (size_t i = 0; i < 6; ++i){
        digits[i] = hex_digit(text[i + 1]);

        if (digits[i] < 0){
            return false;
        }
    }
    //checking #RRGGBB format
    *color = (CengUIColor){
        .r = (unsigned char)(digits[0] * 16 + digits[1]),
        .g = (unsigned char)(digits[2] * 16 + digits[3]),
        .b = (unsigned char)(digits[4] * 16 + digits[5]),
        .a = 255
    };

    return true;
}

static bool parse_bezier(const char *text, CengUICubicBezier *bezier)
{
    const char prefix[] = "cubic-bezier(";
    if (strncmp(text, prefix, sizeof(prefix) - 1) != 0){
        return false;
    }

    const char *p = text + sizeof(prefix) - 1; //p = prefix
    float values[4];

    for (int i = 0; i < 4; ++i){
        char *end;
        values[i] = strtof(p, &end);

        if (end == p || !isfinite(values[i])){
            return false;
        }

        p = end;
        while (isspace((unsigned char)*p)){
            ++p;
        }

        if (i < 3){
            if (*p != ','){
                return false;
            }
            ++p;
        }
    }

    if (*p != ')'){
        return false;
    }
    ++p;

    while (isspace((unsigned char)*p)){
        ++p;
    }

    if (*p != '\0' ||
        values[0] < 0.0f || values[0] > 1.0f ||
        values[2] < 0.0f || values[2] > 1.0f){
        return false;
    }

    *bezier = (CengUICubicBezier){
        .x1 = values[0],
        .y1 = values[1],
        .x2 = values[2],
        .y2 = values[3]
    };

    return true;
}

static bool parse_transition(
    const char *value,
    float *seconds,
    CengUIEasing *easing,
    CengUICubicBezier *bezier
){
    char property[32];
    char duration[32];
    int timing_start = 0;

    if (sscanf(value, "%31s %31s %n",
               property, duration, &timing_start) != 2 ||
        timing_start == 0 ||
        strcmp(property, "background-color") != 0) {
        return false;
    }

    char *end;
    double amount = strtod(duration, &end);

    if (end == duration || !isfinite(amount) || amount < 0.0){
        return false;
    }

    // style provided time format check
    if (strcmp(end, "ms") == 0){
        amount /= 1000.0;
    } else if (strcmp(end, "s") != 0){
        return false;
    }

    if (amount > FLT_MAX){
        return false;
    }

    const char *timing = value + timing_start;

    // style provided easing format check
    if (strcmp(timing, "ease") == 0){
        *easing = CENG_UI_EASING_EASE;
    } else if (strcmp(timing, "ease-in") == 0){
        *easing = CENG_UI_EASING_EASE_IN;
    } else if (strcmp(timing, "ease-out") == 0){
        *easing = CENG_UI_EASING_EASE_OUT;
    } else if (strcmp(timing, "ease-in-out") == 0){
        *easing = CENG_UI_EASING_EASE_IN_OUT;
    } else if (strcmp(timing, "linear") == 0){
        *easing = CENG_UI_EASING_LINEAR;
    } else if (parse_bezier(timing, bezier)){
        *easing = CENG_UI_EASING_CUBIC_BEZIER;
    } else {
        return false;
    }

    *seconds = (float)amount;
    return true;
}

static bool valid_selector(const char *selector)
{
    if (strcmp(selector, "button") == 0 ||
        strcmp(selector, "label") == 0 ||
        strcmp(selector, "button:hover") == 0 ||
        strcmp(selector, "button:active") == 0 ||
        strcmp(selector, "button:pressed") == 0){
        return true;
    }

    if (selector[0] != '#' || selector[1] == '\0'){
        return false;
    }

    for (const char *p = selector + 1; *p; ++p){
        if (!isalnum((unsigned char)*p) && *p != '-' && *p != '_'){
            return false;
        }
    }

    return true;
}

bool ceng_ui_style_load(
    const char *path,
    CengUIStylesheet *stylesheet,
    CengUIStyleError *error
){
    if (!error){
        return false;
    }

    *error = (CengUIStyleError){0};

    if (!path || !stylesheet){
        snprintf(error->message, sizeof(error->message),
                    "Invalid stylesheet argumants.");
        return false;
    }

    FILE *file = fopen(path, "rb");

    if (!file){
        snprintf(error->message, sizeof(error->message),
                    "Cannot open stylesheet: %s", path);
        return false;
    }

    CengUIStylesheet parsed = {0};
    CengUIStyleRule *current = NULL;
    char buffer[256];
    char failure_detail[256];
    unsigned long line = 0;
    const char *failure = NULL;

    while (fgets(buffer, sizeof(buffer), file)){
        ++line;

        size_t length = strlen(buffer);

        if (length > 0 && buffer[length - 1] != '\n'){
            int next = fgetc(file);

            if (next != EOF){
                failure = "Line is too long";
                break;
            }

            if (ferror(file)){
                failure = "Cannot read stylesheet.";
                break;
            }
        }

        char *text = trim(buffer);

        if (*text == '\0'){
            continue;
        }

        if (!current){
            size_t text_length = strlen(text);

            if (text_length == 0 || text[text_length - 1] != '{'){
                failure = "Expected a selector followed by '{'.";
                break;
            }

            text[text_length - 1] = '\0';
            char *selector = trim(text);

            if (!valid_selector(selector)){
                snprintf(failure_detail, sizeof(failure_detail),
                         "Unsupported selector: %.230s", selector);
                failure = failure_detail;
                break;
            }

            if (strlen(selector) >= CENG_UI_MAX_SELECTOR){
                failure = "Selection is too long.";
                break;
            }

            if (parsed.count >= CENG_UI_MAX_STYLE_RULES){
                failure = "Too many style rules.";
                break;
            }

            current = &parsed.rules[parsed.count++];
            strcpy(current->selector, selector);
            continue;
        }

        if (strcmp(text, "}") == 0){
            current = NULL;
            continue;
        }

        size_t text_length = strlen(text);

        if (text_length == 0 || text[text_length - 1] != ';'){
            failure = "Expected a property ending in ';'";
            break;
        }

        text[text_length - 1] = '\0';
        char *colon = strchr(text, ':');

        if (!colon){
            failure = "Expected ':' after property name";
            break;
        }

        *colon = '\0';
        char *property = trim(text);
        char *value = trim(colon + 1);

        //transition handle
        if (strcmp(property, "transition") == 0){
            if (!parse_transition(
                value,
                &current->background_transition_seconds,
                &current->background_transition_easing,
                &current->background_transition_bezier)){
                failure = "Unsupported transition";
                break;
            }

            current->has_background_transition = true;
            continue;
        }

        //color handle
        CengUIColor color;

        if (!parse_color(value, &color)){
            failure = "Expected a color in #RRGGBB format";
            break;
        }

        if (strcmp(property, "background") == 0 || 
            strcmp(property, "background-color") == 0){
            current->background = color;
            current->has_background = true;
        } else if (strcmp(property, "color") == 0){
            current->foreground = color;
            current->has_foreground = true;
        } else{
            snprintf(failure_detail, sizeof(failure_detail),
                     "Unsupported property: %.230s", property);
            failure = failure_detail;
            break;
        }
    }

    if (!failure && ferror(file)){
        failure = "Cannot read stylesheet";
    }

    if (!failure && current){
        failure = "Missing closing '}'";
    }

    if (fclose(file) != 0 && !failure){
        failure = "Cannot close stylesheet";
    }

    if (failure){
        error->line = line;
        snprintf(error->message, sizeof(error->message), "%s", failure);
        return false;
    }

    *stylesheet = parsed;
    return true;
}

static void apply_rule(
    const CengUIStyleRule *rule,
    CengUIButton *button
){
    if (rule->has_background){
        button->background = rule->background;
    }

     if (rule->has_foreground){
        button->foreground = rule->foreground;
    }
}

static void apply_button_rule(
    const CengUIStyleRule *rule,
    CengUIButton *button
){
    apply_rule(rule, button);

    if (rule->has_background_transition){
        button->background_transition_seconds = rule->background_transition_seconds;
        button->background_transition_easing = rule->background_transition_easing;
        button->background_transition_bezier = rule->background_transition_bezier;
    }
}

void ceng_ui_style_button(
    const CengUIStylesheet *stylesheet,
    const char *id,
    CengUIButton *button
){
    //applying general rules and then more specific ID ones.
    for (size_t i = 0; i < stylesheet->count; ++i){
        const CengUIStyleRule *rule = &stylesheet->rules[i];

        if (strcmp(rule->selector, "button") == 0){
            apply_button_rule(rule, button);
        }
    }

    for (size_t i = 0; i < stylesheet->count; ++i){
        const CengUIStyleRule *rule = &stylesheet->rules[i];

        if (rule->selector[0] == '#' && strcmp(rule->selector + 1, id) == 0){
            apply_button_rule(rule,button);
        }
    }
    // hover and press logic
    CengUIButton hover = *button;
    CengUIButton pressed = *button;

    button->has_hover_style = false;
    button->has_pressed_style = false;

    for (size_t i = 0; i < stylesheet->count; ++i){
        const CengUIStyleRule *rule = &stylesheet->rules[i];

        if (strcmp(rule->selector, "button:hover") == 0){
            apply_rule(rule, &hover);
            button->has_hover_style = true;
        } else if (strcmp(rule->selector, "button:pressed") == 0 ||
                   strcmp(rule->selector, "button:active") == 0){
            apply_rule(rule, &pressed);
            button->has_pressed_style = true;
        }
    }
    
    button->hover_background = hover.background;
    button->hover_foreground = hover.foreground;
    button->pressed_background = pressed.background;
    button->pressed_foreground = pressed.foreground;
}

void ceng_ui_style_label(
    const CengUIStylesheet *stylesheet,
    const char *id,
    CengUILabel *label
){
    for (size_t i = 0; i < stylesheet->count; ++i){
        const CengUIStyleRule *rule = &stylesheet->rules[i];

        if (strcmp(rule->selector, "label") == 0 && rule->has_foreground){
            label->color = rule->foreground;
        }
    }

    if (!id || !id[0]){
        return;
    }

    for (size_t i = 0; i < stylesheet->count; ++i){
        const CengUIStyleRule *rule = &stylesheet->rules[i];

        if (rule->selector[0] == '#' &&
            strcmp(rule->selector + 1, id) == 0 &&
            rule->has_foreground){
            label->color = rule->foreground;
        }
    }
}