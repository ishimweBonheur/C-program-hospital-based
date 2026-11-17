#include "discounts.h"
#include "../utils/validation.h"
#include "../history/history.h"
#include <math.h>
#include <string.h>
bool bill_discount(Store *s,const char *id,double pct,const char *reason,char *e) {
    Bill *b=bill_find(s,id);
    if(!b) return fail(e,"Bill not found.");
    if(b->paid) return fail(e,"Cannot discount a paid bill.");
    if(!isfinite(pct)||pct<5||pct>20) return fail(e,"Discount must be between 5 and 20 percent. Bill unchanged.");
    if(strcmp(reason,"Staff")&&strcmp(reason,"Charity")&&strcmp(reason,"Senior citizen")) return fail(e,"Choose Staff, Charity or Senior citizen.");
    if(!history_room(s,e)) return false;
    b->discount=pct;
    g_strlcpy(b->reason,reason,TEXT);
    history_add(s,b->patient,"","Apply discount (replaces previous discount)");
    return true;
}
