#include "billing_table.h"
#include "../utils/dialogs.h"
#include "../utils/validation.h"
#include "../utils/date_utils.h"
#include "billing_view.h"
#include "billing.h"
void billing_page(AppContext *ctx,GtkWidget *box) {
    Store *s=ctx->store;
    GtkWidget *bar=ui_toolbar(box);
    ui_button(bar,"Generate bill",bill_form_show,ctx);
    ui_button(bar,"Itemized bill",bill_open_show,ctx);
    ui_button(bar,"Mark Paid",bill_pay_show,ctx);
    ui_button(bar,"Discount",bill_discount_show,ctx);
    ui_button(bar,"Export",bill_export_show,ctx);
    const char *columns[]= {
        "Bill ID","Patient","Gross (RWF)","Insurance coverage","Discount %","Payable (RWF)","Status"
    };
    GtkListStore *model=ui_table(ctx,box,columns,G_N_ELEMENTS(columns));
    for(unsigned i=0;i<s->nb;i++) {
        Bill *b=&s->bills[i];
        char gross[40],coverage[40],discount[32],payable[40];
        g_snprintf(gross,sizeof gross,"%.2f",bill_total(b));
        g_snprintf(coverage,sizeof coverage,"%.2f",b->coverage);
        g_snprintf(discount,sizeof discount,"%.2f",b->discount);
        g_snprintf(payable,sizeof payable,"%.2f",bill_payable(b));
        const char *row[]= {
            b->id,b->patient,gross,coverage,discount,payable,b->paid?"Paid":"Unpaid"
        };
        ui_row(model,row,b->paid?"#237544":"#183b46",b->paid?PANGO_WEIGHT_NORMAL:PANGO_WEIGHT_BOLD);
    }
}
