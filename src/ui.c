#include "hospital.h"
#include "utils.h"
#include "app.h"

/* dialogs */
#include <string.h>
char **dialog_form(AppContext *ctx, const char *title, const Field *fields, int count)
{
    GtkWidget *d = gtk_dialog_new_with_buttons(title, GTK_WINDOW(ctx->window), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, "Cancel", GTK_RESPONSE_CANCEL, "Save", GTK_RESPONSE_ACCEPT, NULL);
    gtk_window_set_default_size(GTK_WINDOW(d), 560, 450);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL), *grid = gtk_grid_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), grid);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 18);
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 16);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(d))), scroll, TRUE, TRUE, 0);
    GtkWidget **inputs = g_new0(GtkWidget *, count);
    const char *days[] = {
        "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
    for (int i = 0; i < count; i++)
    {
        GtkWidget *label = gtk_label_new(fields[i].label);
        gtk_widget_set_halign(label, GTK_ALIGN_START);
        gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
        gtk_grid_attach(GTK_GRID(grid), label, 0, i, 1, 1);
        if (fields[i].choices && !strcmp(fields[i].choices, "@days"))
        {
            inputs[i] = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
            for (int j = 0; j < 7; j++)
                gtk_box_pack_start(GTK_BOX(inputs[i]), gtk_check_button_new_with_label(days[j]), FALSE, FALSE, 0);
        }
        else if (fields[i].choices && !strcmp(fields[i].choices, "@text"))
        {
            inputs[i] = gtk_text_view_new();
            gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(inputs[i]), GTK_WRAP_WORD_CHAR);
            gtk_widget_set_size_request(inputs[i], 260, 90);
            gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(inputs[i])), fields[i].initial ? fields[i].initial : "", -1);
        }
        else if (fields[i].choices)
        {
            inputs[i] = gtk_combo_box_text_new();
            char **options = g_strsplit(fields[i].choices, "|", -1);
            for (int j = 0; options[j]; j++)
                gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(inputs[i]), options[j]);
            gtk_combo_box_set_active(GTK_COMBO_BOX(inputs[i]), 0);
            g_strfreev(options);
        }
        else
        {
            inputs[i] = gtk_entry_new();
            gtk_entry_set_max_length(GTK_ENTRY(inputs[i]), fields[i].limit ? fields[i].limit : TEXT - 1);
            gtk_entry_set_text(GTK_ENTRY(inputs[i]), fields[i].initial ? fields[i].initial : "");
        }
        gtk_widget_set_hexpand(inputs[i], TRUE);
        gtk_grid_attach(GTK_GRID(grid), inputs[i], 1, i, 1, 1);
    }
    gtk_widget_show_all(d);
    char **values = NULL;
    while (gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_ACCEPT)
    {
        values = g_new0(char *, count + 1);
        for (int i = 0; i < count; i++)
        {
            if (fields[i].choices && !strcmp(fields[i].choices, "@days"))
            {
                unsigned mask = 0, j = 0;
                GList *children = gtk_container_get_children(GTK_CONTAINER(inputs[i]));
                for (GList *l = children; l; l = l->next, j++)
                    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(l->data)))
                        mask |= 1u << j;
                values[i] = g_strdup_printf("%u", mask);
                g_list_free(children);
            }
            else if (GTK_IS_TEXT_VIEW(inputs[i]))
            {
                GtkTextBuffer *b = gtk_text_view_get_buffer(GTK_TEXT_VIEW(inputs[i]));
                GtkTextIter a, z;
                gtk_text_buffer_get_bounds(b, &a, &z);
                values[i] = gtk_text_buffer_get_text(b, &a, &z, FALSE);
            }
            else if (GTK_IS_COMBO_BOX_TEXT(inputs[i]))
                values[i] = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(inputs[i]));
            else
                values[i] = g_strdup(gtk_entry_get_text(GTK_ENTRY(inputs[i])));
            g_strstrip(values[i]);
        }
        bool valid = true;
        for (int i = 0; i < count; i++)
        {
            int limit = fields[i].limit ? fields[i].limit : TEXT - 1;
            if (strlen(values[i]) > (size_t)limit || !g_utf8_validate(values[i], -1, NULL))
                valid = false;
        }
        if (valid)
            break;
        g_strfreev(values);
        values = NULL;
        dialog_message(ctx, true, "A field exceeds its storage limit. Shorten the text and save again.");
    }
    g_free(inputs);
    gtk_widget_destroy(d);
    return values;
}
void dialog_message(AppContext *ctx, bool error, const char *message)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(ctx->window), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, error ? GTK_MESSAGE_ERROR : GTK_MESSAGE_INFO, GTK_BUTTONS_OK, "%s", message);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}
bool dialog_confirm(AppContext *ctx, const char *message)
{
    GtkWidget *d = gtk_message_dialog_new(GTK_WINDOW(ctx->window), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO, "%s", message);
    bool yes = gtk_dialog_run(GTK_DIALOG(d)) == GTK_RESPONSE_YES;
    gtk_widget_destroy(d);
    return yes;
}
void dialog_text(AppContext *ctx, const char *title, const char *text)
{
    GtkWidget *d = gtk_dialog_new_with_buttons(title, GTK_WINDOW(ctx->window), GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT, "Close", GTK_RESPONSE_CLOSE, NULL);
    gtk_window_set_default_size(GTK_WINDOW(d), 740, 560);
    GtkWidget *sc = gtk_scrolled_window_new(NULL, NULL), *v = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(v), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(v), TRUE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(v), GTK_WRAP_WORD_CHAR);
    gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(v)), text, -1);
    gtk_container_add(GTK_CONTAINER(sc), v);
    gtk_box_pack_start(GTK_BOX(gtk_dialog_get_content_area(GTK_DIALOG(d))), sc, TRUE, TRUE, 0);
    gtk_widget_show_all(d);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}
char *ui_selected(AppContext *ctx)
{
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (ctx->table && gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(ctx->table)), &model, &iter))
    {
        char *id;
        gtk_tree_model_get(model, &iter, 0, &id, -1);
        return id;
    }
    return g_strdup("");
}
bool ui_commit(AppContext *ctx, Store *backup, bool success, char *e, const char *message)
{
    if (success)
        success = storage_save(ctx->store, "data", e);
    if (!success)
        memcpy(ctx->store, backup, sizeof *backup);
    g_free(backup);
    app_refresh(ctx);
    dialog_message(ctx, !success, success ? message : e);
    return success;
}
GtkWidget *ui_toolbar(GtkWidget *box)
{
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_pack_start(GTK_BOX(box), bar, FALSE, FALSE, 0);
    return bar;
}
void ui_button(GtkWidget *bar, const char *label, void (*action)(AppContext *), AppContext *ctx)
{
    GtkWidget *b = gtk_button_new_with_label(label);
    g_signal_connect_swapped(b, "clicked", G_CALLBACK(action), ctx);
    gtk_box_pack_start(GTK_BOX(bar), b, FALSE, FALSE, 0);
}
GtkListStore *ui_table(AppContext *ctx, GtkWidget *box, const char *const *columns, int count)
{
    GType *types = g_new(GType, count + 2);
    for (int i = 0; i < count + 1; i++)
        types[i] = G_TYPE_STRING;
    types[count + 1] = G_TYPE_INT;
    GtkListStore *model = gtk_list_store_newv(count + 2, types);
    g_free(types);
    GtkWidget *view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(model));
    ctx->table = view;
    for (int i = 0; i < count; i++)
    {
        GtkCellRenderer *cell = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(columns[i], cell, "text", i, "foreground", count, "weight", count + 1, NULL);
        if (!strcmp(columns[i], "Allergies"))
        {
            gtk_tree_view_column_clear_attributes(c, cell);
            gtk_tree_view_column_add_attribute(c, cell, "text", i);
            gtk_tree_view_column_add_attribute(c, cell, "weight", count + 1);
            g_object_set(cell, "foreground", "#b66a00", NULL);
        }
        gtk_tree_view_column_set_resizable(c, TRUE);
        gtk_tree_view_column_set_sort_column_id(c, i);
        gtk_tree_view_append_column(GTK_TREE_VIEW(view), c);
    }
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), view);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);
    g_object_unref(model);
    return model;
    /* tree view owns the model */
}
void ui_row(GtkListStore *model, const char *const *values, const char *color, int weight)
{
    int n = gtk_tree_model_get_n_columns(GTK_TREE_MODEL(model)) - 2;
    GtkTreeIter iter;
    gtk_list_store_append(model, &iter);
    for (int i = 0; i < n; i++)
        gtk_list_store_set(model, &iter, i, values[i], -1);
    gtk_list_store_set(model, &iter, n, color, n + 1, weight, -1);
}
