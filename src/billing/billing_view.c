#include "billing_view.h"
#include "billing.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include <string.h>
#include "discounts.h"
#include "../storage/storage.h"
void bill_form_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Patient ID",NULL,"",127
        },  {
            "Medicine charges (RWF)",NULL,"0",32
        },  {
            "Laboratory charges (RWF)",NULL,"0",32
        }
    };
    char **v=dialog_form(ctx,"Generate bill",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    double medicine,laboratory;
    if(!amount_parse(v[1],&medicine)||!amount_parse(v[2],&laboratory))fail(e,"Enter nonnegative numeric charges.");
    else ok=bill_generate(ctx->store,v[0],medicine,laboratory,e);
    g_strfreev(v);
    if(ui_commit(ctx,backup,ok,e,"Bill generated and saved as Unpaid.")) {
        char *text=bill_text(&ctx->store->bills[ctx->store->nb-1]);
        dialog_text(ctx,"Itemized bill",text);
        g_free(text);
    }
}
void bill_pay_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Bill ID",NULL,selected,127
        }
    };
    char **v=dialog_form(ctx,"Mark bill paid",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    ok=bill_pay(ctx->store,v[0],e);
    g_strfreev(v);
    ui_commit(ctx,backup,ok,e,"Bill marked Paid.");
}
void bill_discount_show(AppContext *ctx) {
    char *selected=ui_selected(ctx);
    char today[11];
    date_today(today);
    const Field fields[]= {
        {
            "Bill ID",NULL,selected,127
        },  {
            "Discount percentage (5-20)",NULL,"5",16
        },  {
            "Reason","Staff|Charity|Senior citizen",NULL,0
        }
    };
    char **v=dialog_form(ctx,"Apply discount",fields,G_N_ELEMENTS(fields));
    g_free(selected);
    if(!v)return;
    char e[LONG_TEXT]="";
    Store *backup=g_memdup2(ctx->store,sizeof(Store));
    bool ok=false;
    double pct;
    if(!amount_parse(v[1],&pct))fail(e,"Enter a numeric discount from 5 to 20.");
    else ok=bill_discount(ctx->store,v[0],pct,v[2],e);
    char *bill_id=g_strdup(v[0]);
    g_strfreev(v);
    if(ui_commit(ctx,backup,ok,e,"Discount saved.")) {
        char *text=bill_text(bill_find(ctx->store,bill_id));
        dialog_text(ctx,"Discounted bill",text);
        g_free(text);
    }
    g_free(bill_id);
}
void bill_open_show(AppContext *ctx) {
    char *id=ui_selected(ctx);
    Bill *b=bill_find(ctx->store,id);
    g_free(id);
    if(!b) {
        dialog_message(ctx,true,"Select a bill in the table.");
        return;
    }
    char *text=bill_text(b);
    dialog_text(ctx,"Itemized bill",text);
    g_free(text);
}
void bill_export_show(AppContext *ctx) {
    char *id=ui_selected(ctx);
    Bill *b=bill_find(ctx->store,id);
    g_free(id);
    if(!b) {
        dialog_message(ctx,true,"Select a bill in the table.");
        return;
    }
    char e[LONG_TEXT],*text=bill_text(b);
    bool ok=storage_export("exports/bills",b->id,text,e);
    g_free(text);
    dialog_message(ctx,!ok,ok?"Bill exported to exports/bills/.":e);
}
