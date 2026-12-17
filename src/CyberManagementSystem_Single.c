
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <limits.h>

#define CN 50
#define PN 20
#define AN 100
#define TN 50
#define SN 1000
#define PAYN 1000
#define QN 100
#define RATE 50.0

typedef struct Customer
{
    int id;
    char name[CN], phone[PN], email[CN], addr[AN];
    struct Customer *next;
} Customer;

typedef struct
{
    int id, status, sid;
    char name[CN];
    double rate;
} Terminal;
typedef struct
{
    int id, cid, tid, status, payid;
    char cname[CN];
    time_t start, end;
    double mins, rate, amt;
} Session;
typedef struct
{
    int id, sid, cid;
    char cname[CN], method[20];
    time_t paid;
    double amt;
} Payment;
typedef struct
{
    int cid;
    char cname[CN];
    time_t joined;
} Wait;

Customer *chead = NULL;
int nextCid = 1, nextTid = 1, nextSid = 1, nextPid = 1;
Terminal terms[TN];
int tcount = 0;
Session sess[SN];
int scount = 0;
Payment pays[PAYN];
int pcount = 0;
Wait queue[QN];
int qf = 0, qr = -1, qcount = 0;

/* ---------- forward declarations ---------- */
static void cLoad(void), cSave(void), cMenu(void), cShow(void);
static void tLoad(void), tSave(void), tInit(void), tMenu(void), tShow(int);
static void sLoad(void), sSave(void), sMenu(void), sShowActive(void), sShowHistory(void), sReconcile(void);
static void pLoad(void), pSave(void), pMenu(void), pShowHistory(void), showBill(int);
static void qLoad(void), qSave(void), qPrune(void), qShow(void), qMenu(void);
static int cCount(void), activeC(int), activeCount(void), qHas(int), qRemove(int);
static int startSess(int), qServe(void), qEnqueue(int, const char *, time_t);
static Customer *cFind(int);
static Terminal *tFind(int), *tAvail(void);
static Session *findSess(int);
static Payment *findPaySess(int);
static int tAvailCount(void);
static void tSet(int, int), tLabel(int, char *, int);
static double calc(time_t, time_t, double, double *, int *);
static int recordPay(int, int, const char *, time_t, double);
static void searchMenu(void);

/* basic helpers  */
static void clear(void)
{
#ifdef _WIN32
    system("cls");
#else
    printf("\033[2J\033[H");
#endif
}
static void pause_(void)
{
    printf("\nPress Enter to continue...");
    fflush(stdout);
    getchar();
}
static void line(int n)
{
    int i;
    for (i = 0; i < n; i++) putchar('-');
    putchar('\n');
}
static void cp(char *d, const char *s, int n)
{
    snprintf(d, (size_t)n, "%s", s ? s : "");
}
static void trim(char *s)
{
    char *p = s;
    size_t n;
    while (*p && isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
}
static void strin(const char *p, char *b, int n)
{
    if (p) printf("%s", p);
    if (!fgets(b, n, stdin))
    {
        b[0] = '\0';
        return;
    }
    if (!strchr(b, '\n'))
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
    }
    b[strcspn(b, "\r\n")] = '\0';
}
static void getstr(const char *p, char *b, int n)
{
    do
    {
        strin(p, b, n);
        trim(b);
        if (!*b) puts("  Input cannot be empty.");
    }
    while (!*b);
}
static int geti(const char *p, int lo, int hi)
{
    char b[80], extra;
    int v;
    for (;;)
    {
        strin(p, b, sizeof b);
        if (sscanf(b, "%d %c", &v, &extra) == 1 && v >= lo && v <= hi) return v;
        printf("  Enter a number from %d to %d.\n", lo, hi);
    }
}
static double getd(const char *p, double lo, double hi)
{
    char b[80], extra;
    double v;
    for (;;)
    {
        strin(p, b, sizeof b);
        if (sscanf(b, "%lf %c", &v, &extra) == 1 && v >= lo && v <= hi) return v;
        printf("  Enter a number from %.2f to %.2f.\n", lo, hi);
    }
}
static int ask(const char *p)
{
    return geti(p, 0, 1);
}
static void dt(time_t t, char *out)
{
    if (t <= 0)
    {
        cp(out, "---", 32);
        return;
    }
    strftime(out, 32, "%d-%m-%Y %H:%M:%S", localtime(&t));
}
static int hasText(const char *t, const char *p)
{
    if (!*p) return 1;
    for (; *t; t++)
    {
        const char *a = t, *b = p;
        while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b))
        {
            a++;
            b++;
        }
        if (!*b) return 1;
    }
    return 0;
}
static int okPhone(const char *s)
{
    int d = 0;
    for (; *s; s++)
    {
        if (isdigit((unsigned char)*s)) d++;
        else if (!strchr("+- ()", *s)) return 0;
    }
    return d >= 6;
}

/* ---------- file handling ---------- */
static void cLoad(void)
{
    FILE *f = fopen("single_customers.dat", "rb");
    int n = 0, i, mx = 0;
    if (!f) return;
    if (fread(&n, sizeof n, 1, f) != 1)
    {
        fclose(f);
        return;
    }
    for (i = 0; i < n; i++)
    {
        Customer *c = (Customer *)malloc(sizeof(Customer));
        if (!c) break;
        memset(c, 0, sizeof(Customer));
        if (fread(&c->id, sizeof c->id, 1, f) != 1 ||
                fread(c->name, 1, CN, f) != CN || fread(c->phone, 1, PN, f) != PN ||
                fread(c->email, 1, CN, f) != CN || fread(c->addr, 1, AN, f) != AN)
        {
            free(c);
            break;
        }
        c->next = NULL;
        if (!chead) chead = c;
        else
        {
            Customer *p = chead;
            while (p->next) p = p->next;
            p->next = c;
        }
        if (c->id > mx) mx = c->id;
    }
    fclose(f);
    nextCid = mx + 1;
}
static void cSave(void)
{
    FILE *f = fopen("single_customers.dat", "wb");
    Customer *c;
    int n = cCount();
    if (!f)
    {
        puts("  Could not save customers.");
        return;
    }
    fwrite(&n, sizeof n, 1, f);
    for (c = chead; c; c = c->next)
    {
        fwrite(&c->id, sizeof c->id, 1, f);
        fwrite(c->name, 1, CN, f);
        fwrite(c->phone, 1, PN, f);
        fwrite(c->email, 1, CN, f);
        fwrite(c->addr, 1, AN, f);
    }
    fclose(f);
}
static void tLoad(void)
{
    FILE *f = fopen("single_terminals.dat", "rb");
    int n = 0, i, mx = 0;
    if (!f) return;
    if (fread(&n, sizeof n, 1, f) != 1)
    {
        fclose(f);
        return;
    }
    if (n < 0) n = 0;
    if (n > TN) n = TN;
    tcount = 0;
    for (i = 0; i < n; i++)
    {
        if (fread(&terms[i], sizeof(Terminal), 1, f) != 1) break;
        if (terms[i].id > mx) mx = terms[i].id;
        tcount++;
    }
    fclose(f);
    nextTid = mx + 1;
}
static void tSave(void)
{
    FILE *f = fopen("single_terminals.dat", "wb");
    if (!f)
    {
        puts("  Could not save terminals.");
        return;
    }
    fwrite(&tcount, sizeof tcount, 1, f);
    if (tcount) fwrite(terms, sizeof(Terminal), (size_t)tcount, f);
    fclose(f);
}
static void sLoad(void)
{
    FILE *f = fopen("single_sessions.dat", "rb");
    int n = 0, i, mx = 0;
    if (!f) return;
    if (fread(&n, sizeof n, 1, f) != 1)
    {
        fclose(f);
        return;
    }
    if (n < 0) n = 0;
    if (n > SN) n = SN;
    scount = 0;
    for (i = 0; i < n; i++)
    {
        if (fread(&sess[i], sizeof(Session), 1, f) != 1) break;
        if (sess[i].id > mx) mx = sess[i].id;
        scount++;
    }
    fclose(f);
    nextSid = mx + 1;
}
static void sSave(void)
{
    FILE *f = fopen("single_sessions.dat", "wb");
    if (!f)
    {
        puts("  Could not save sessions.");
        return;
    }
    fwrite(&scount, sizeof scount, 1, f);
    if (scount) fwrite(sess, sizeof(Session), (size_t)scount, f);
    fclose(f);
}
static void pLoad(void)
{
    FILE *f = fopen("single_payments.dat", "rb");
    int n = 0, i, mx = 0;
    if (!f) return;
    if (fread(&n, sizeof n, 1, f) != 1)
    {
        fclose(f);
        return;
    }
    if (n < 0) n = 0;
    if (n > PAYN) n = PAYN;
    pcount = 0;
    for (i = 0; i < n; i++)
    {
        if (fread(&pays[i], sizeof(Payment), 1, f) != 1) break;
        if (pays[i].id > mx) mx = pays[i].id;
        pcount++;
    }
    fclose(f);
    nextPid = mx + 1;
}
static void pSave(void)
{
    FILE *f = fopen("single_payments.dat", "wb");
    if (!f)
    {
        puts("  Could not save payments.");
        return;
    }
    fwrite(&pcount, sizeof pcount, 1, f);
    if (pcount) fwrite(pays, sizeof(Payment), (size_t)pcount, f);
    fclose(f);
}
static void qLoad(void)
{
    FILE *f = fopen("single_waiting.dat", "rb");
    int n = 0, i;
    if (!f) return;
    if (fread(&n, sizeof n, 1, f) != 1)
    {
        fclose(f);
        return;
    }
    if (n < 0) n = 0;
    if (n > QN) n = QN;
    qf = 0;
    qr = -1;
    qcount = 0;
    for (i = 0; i < n; i++)
    {
        if (fread(&queue[i], sizeof(Wait), 1, f) != 1) break;
        qr = i;
        qcount++;
    }
    fclose(f);
}
static void qSave(void)
{
    FILE *f = fopen("single_waiting.dat", "wb");
    int i;
    if (!f) return;
    fwrite(&qcount, sizeof qcount, 1, f);
    for (i = 0; i < qcount; i++) fwrite(&queue[(qf + i) % QN], sizeof(Wait), 1, f);
    fclose(f);
}

/* ---------- customer linked list ---------- */
static Customer *cFind(int id)
{
    Customer *c;
    for (c = chead; c; c = c->next) if (c->id == id) return c;
    return NULL;
}
static int cCount(void)
{
    int n = 0;
    Customer *c;
    for (c = chead; c; c = c->next) n++;
    return n;
}
static void cShow(void)
{
    Customer *c;
    puts("");
    line(100);
    printf("%-5s %-24s %-16s %-24s %-28s\n", "ID", "Name", "Phone", "Email", "Address");
    line(100);
    for (c = chead; c; c = c->next)
        printf("%-5d %-24.24s %-16.16s %-24.24s %-28.28s\n", c->id, c->name, c->phone, c->email, c->addr);
    line(100);
    printf("Total customers: %d\n", cCount());
}
static void cAdd(void)
{
    char name[CN], phone[PN], email[CN], addr[AN];
    Customer *c, *x;
    puts("\n--- Add Customer ---");
    do
    {
        getstr("Name: ", name, CN);
        if (strlen(name) < 2) puts("  Name too short.");
    }
    while (strlen(name) < 2);
    for (;;)
    {
        getstr("Phone: ", phone, PN);
        if (!okPhone(phone))
        {
            puts("  Invalid phone.");
            continue;
        }
        for (x = chead; x; x = x->next) if (!strcmp(x->phone, phone)) break;
        if (x)
        {
            puts("  Phone already used.");
            continue;
        }
        break;
    }
    strin("Email (optional): ", email, CN);
    trim(email);
    strin("Address (optional): ", addr, AN);
    trim(addr);
    c = (Customer *)malloc(sizeof(Customer));
    if (!c)
    {
        puts("  Memory error.");
        return;
    }
    memset(c, 0, sizeof(Customer));
    c->id = nextCid++;
    cp(c->name, name, CN);
    cp(c->phone, phone, PN);
    cp(c->email, email, CN);
    cp(c->addr, addr, AN);
    if (!chead) chead = c;
    else
    {
        x = chead;
        while (x->next) x = x->next;
        x->next = c;
    }
    cSave();
    printf("Customer added. ID = %d\n", c->id);
}
static void cUpdate(void)
{
    int id = geti("Customer ID: ", 1, INT_MAX);
    char b[AN];
    Customer *c = cFind(id), *x;
    if (!c)
    {
        puts("Not found.");
        return;
    }
    printf("Current: %d %s %s\n", c->id, c->name, c->phone);
    strin("New name (Enter=keep): ", b, CN);
    trim(b);
    if (*b) cp(c->name, b, CN);
    strin("New phone (Enter=keep): ", b, PN);
    trim(b);
    if (*b)
    {
        if (!okPhone(b)) puts("Invalid phone, not changed.");
        else
        {
            for (x = chead; x; x = x->next) if (x->id != c->id && !strcmp(x->phone, b)) break;
            if (x) puts("Phone already used, not changed.");
            else cp(c->phone, b, PN);
        }
    }
    strin("New email (Enter=keep): ", b, CN);
    trim(b);
    if (*b) cp(c->email, b, CN);
    strin("New address (Enter=keep): ", b, AN);
    trim(b);
    if (*b) cp(c->addr, b, AN);
    cSave();
    puts("Customer updated.");
}
static void cDelete(void)
{
    int id = geti("Customer ID: ", 1, INT_MAX);
    Customer *c = cFind(id), *p = NULL, *x;
    if (!c)
    {
        puts("Not found.");
        return;
    }
    if (activeC(id))
    {
        puts("Customer has an active session.");
        return;
    }
    printf("Delete %d %s? ", c->id, c->name);
    if (!ask("(1=Yes): "))
    {
        puts("Cancelled.");
        return;
    }
    for (x = chead; x && x->id != id; x = x->next) p = x;
    if (!x) return;
    if (p) p->next = x->next;
    else chead = x->next;
    free(x);
    cSave();
    qRemove(id);
    puts("Customer deleted. Old sessions are kept.");
}
static void cMenu(void)
{
    int c, id;
    Customer *x;
    do
    {
        clear();
        puts("=== CUSTOMER MANAGEMENT ===");
        puts("1. Add  2. Display all  3. Search by ID  4. Update  5. Delete  0. Back");
        c = geti("Choice: ", 0, 5);
        if (c == 1) cAdd();
        else if (c == 2) cShow();
        else if (c == 3)
        {
            id = geti("Customer ID: ", 1, INT_MAX);
            x = cFind(id);
            if (!x) puts("Not found.");
            else
            {
                puts("");
                line(100);
                printf("%-5s %-24s %-16s %-24s %-28s\n", "ID", "Name", "Phone", "Email", "Address");
                line(100);
                printf("%-5d %-24.24s %-16.16s %-24.24s %-28.28s\n", x->id, x->name, x->phone, x->email, x->addr);
                line(100);
            }
        }
        else if (c == 4) cUpdate();
        else if (c == 5) cDelete();
        if (c) pause_();
    }
    while (c != 0);
}

/* ---------- terminals ---------- */
static Terminal *tFind(int id)
{
    int i;
    for (i = 0; i < tcount; i++) if (terms[i].id == id) return &terms[i];
    return NULL;
}
static Terminal *tAvail(void)
{
    int i;
    for (i = 0; i < tcount; i++) if (!terms[i].status) return &terms[i];
    return NULL;
}
static int tAvailCount(void)
{
    int i, n = 0;
    for (i = 0; i < tcount; i++) if (!terms[i].status) n++;
    return n;
}
static void tSet(int id, int sid)
{
    Terminal *t = tFind(id);
    if (t)
    {
        t->status = sid ? 1 : 0;
        t->sid = sid;
    }
}
static void tLabel(int id, char *o, int n)
{
    Terminal *t = tFind(id);
    cp(o, t ? t->name : "Unknown", n);
}
static void tShow(int mode)
{
    int i, n = 0;
    puts("");
    line(78);
    printf("%-5s %-26s %-11s %-10s %-12s\n", "ID", "Terminal", "Status", "Rate/hr", "Session");
    line(78);
    for (i = 0; i < tcount; i++)
    {
        if (mode == 1 && terms[i].status) continue;
        if (mode == 2 && !terms[i].status) continue;
        printf("%-5d %-26.26s %-11s %-10.2f %-12d\n", terms[i].id, terms[i].name,
               terms[i].status ? "Busy" : "Available", terms[i].rate, terms[i].sid);
        n++;
    }
    line(78);
    printf("Shown: %d   Available: %d   Busy: %d\n", n, tAvailCount(), tcount - tAvailCount());
}
static void tInit(void)
{
    int i;
    tcount = 0;
    nextTid = 1;
    for (i = 0; i < 5; i++)
    {
        memset(&terms[i], 0, sizeof(Terminal));
        terms[i].id = nextTid++;
        snprintf(terms[i].name, CN, "PC-%02d", i + 1);
        terms[i].rate = RATE;
        tcount++;
    }
    tSave();
}
static void tAdd(void)
{
    char name[CN], prompt[80];
    double rate;
    int i;
    Terminal *t;
    if (tcount >= TN)
    {
        puts("Terminal limit reached.");
        return;
    }
    snprintf(prompt, sizeof prompt, "Name [PC-%02d]: ", nextTid);
    strin(prompt, name, CN);
    trim(name);
    if (!*name) snprintf(name, CN, "PC-%02d", nextTid);
    for (i = 0; i < tcount; i++) if (!strcmp(terms[i].name, name))
        {
            puts("Name already used.");
            return;
        }
    rate = getd("Hourly rate (1-1000): ", 1, 1000);
    t = &terms[tcount];
    memset(t, 0, sizeof(Terminal));
    t->id = nextTid++;
    cp(t->name, name, CN);
    t->rate = rate;
    tcount++;
    tSave();
    printf("Terminal added. ID = %d\n", t->id);
}
static void tUpdate(void)
{
    int id = geti("Terminal ID: ", 1, INT_MAX), i;
    char b[CN];
    Terminal *t = tFind(id);
    if (!t)
    {
        puts("Not found.");
        return;
    }
    strin("New name (Enter=keep): ", b, CN);
    trim(b);
    if (*b)
    {
        for (i = 0; i < tcount; i++) if (terms[i].id != id && !strcmp(terms[i].name, b)) break;
        if (i < tcount) puts("Name already used.");
        else cp(t->name, b, CN);
    }
    strin("New rate (Enter=keep): ", b, CN);
    trim(b);
    if (*b)
    {
        char *e;
        double r = strtod(b, &e);
        if (e == b || *e || r < 1 || r > 1000) puts("Invalid rate.");
        else t->rate = r;
    }
    tSave();
    puts("Terminal updated.");
}
static void tMenu(void)
{
    int c;
    do
    {
        clear();
        puts("=== TERMINAL MANAGEMENT ===");
        puts("1. Register  2. All  3. Available  4. Occupied  5. Update  0. Back");
        c = geti("Choice: ", 0, 5);
        if (c == 1) tAdd();
        else if (c == 2) tShow(0);
        else if (c == 3) tShow(1);
        else if (c == 4) tShow(2);
        else if (c == 5) tUpdate();
        if (c) pause_();
    }
    while (c != 0);
}

/* ---------- sessions and billing ---------- */
static Session *findSess(int id)
{
    int i;
    for (i = 0; i < scount; i++) if (sess[i].id == id) return &sess[i];
    return NULL;
}
static int activeC(int cid)
{
    int i;
    for (i = 0; i < scount; i++) if (sess[i].status == 0 && sess[i].cid == cid) return 1;
    return 0;
}
static int activeCount(void)
{
    int i, n = 0;
    for (i = 0; i < scount; i++) if (sess[i].status == 0) n++;
    return n;
}
static void sReconcile(void)
{
    int i, j, changed = 0;
    for (i = 0; i < tcount; i++)
    {
        int st = 0, sid = 0;
        for (j = 0; j < scount; j++) if (sess[j].status == 0 && sess[j].tid == terms[i].id)
            {
                st = 1;
                sid = sess[j].id;
                break;
            }
        if (terms[i].status != st || terms[i].sid != sid)
        {
            terms[i].status = st;
            terms[i].sid = sid;
            changed = 1;
        }
    }
    if (changed) tSave();
}
static double calc(time_t a, time_t b, double rate, double *exact, int *billed)
{
    /* Billing rule: part of a minute counts as one full minute.
       Minimum charge is one minute. */
    double sec = difftime(b, a), m;
    int bm;
    double amt;
    if (sec < 0) sec = 0;
    m = sec / 60.0;
    bm = (int)m;
    if (m > bm) bm++;
    if (bm < 1) bm = 1;
    amt = bm * rate / 60.0;
    amt = (double)((long)(amt * 100 + 0.5)) / 100.0;
    if (exact) *exact = m;
    if (billed) *billed = bm;
    return amt;
}
static int startSess(int cid)
{
    Customer *c;
    Terminal *t;
    Session *s;
    if (scount >= SN) return -3;
    c = cFind(cid);
    if (!c) return -1;
    if (activeC(cid)) return -2;
    t = tAvail();
    if (!t) return 0;
    s = &sess[scount];
    memset(s, 0, sizeof(Session));
    s->id = nextSid++;
    s->cid = c->id;
    cp(s->cname, c->name, CN);
    s->tid = t->id;
    s->start = time(NULL);
    s->rate = t->rate;
    s->status = 0;
    tSet(t->id, s->id);
    scount++;
    sSave();
    tSave();
    return s->id;
}
static void sShowActive(void)
{
    int i, n = 0;
    char a[32];
    puts("\n--- Active Sessions ---");
    line(92);
    printf("%-5s %-5s %-20s %-6s %-20s %8s\n", "ID", "Cust", "Customer", "Term", "Start", "Rate");
    line(92);
    for (i = 0; i < scount; i++) if (sess[i].status == 0)
        {
            dt(sess[i].start, a);
            printf("%-5d %-5d %-20.20s %-6d %-20s %8.2f\n", sess[i].id, sess[i].cid, sess[i].cname, sess[i].tid, a, sess[i].rate);
            n++;
        }
    line(92);
    printf("Active: %d\n", n);
}
static void sShowHistory(void)
{
    int i;
    char a[32], b[32];
    if (!scount)
    {
        puts("No sessions.");
        return;
    }
    puts("\n--- Session History (newest first) ---");
    line(112);
    printf("%-5s %-5s %-18s %-5s %-20s %-20s %7s %9s %-9s\n", "ID", "Cust", "Customer", "Term", "Start", "End", "Minutes", "Amount", "Status");
    line(112);
    for (i = scount - 1; i >= 0; i--)
    {
        dt(sess[i].start, a);
        dt(sess[i].end, b);
        printf("%-5d %-5d %-18.18s %-5d %-20s %-20s %7.2f %9.2f %-9s\n", sess[i].id, sess[i].cid,
               sess[i].cname, sess[i].tid, a, b, sess[i].mins, sess[i].amt, sess[i].status ? "Completed" : "Active");
    }
    line(112);
}
static void sStartUI(void)
{
    int cid, r, c;
    Customer *cu;
    char tl[CN];
    printf("\n--- Start Session ---\nAvailable terminals: %d/%d\n", tAvailCount(), tcount);
    cid = geti("Customer ID: ", 1, INT_MAX);
    r = startSess(cid);
    if (r > 0)
    {
        Session *s = findSess(r);
        tLabel(s->tid, tl, CN);
        printf("Started session #%d: %s on %s (%.2f Taka/hour).\n", s->id, s->cname, tl, s->rate);
        return;
    }
    if (r == -1)
    {
        puts("Customer not found.");
        return;
    }
    if (r == -2)
    {
        puts("Customer already has an active session.");
        return;
    }
    if (r == -3)
    {
        puts("Session storage full.");
        return;
    }
    puts("All terminals are busy.");
    if (qHas(cid))
    {
        puts("Customer is already in the waiting queue.");
        return;
    }
    cu = cFind(cid);
    if (!cu) return;
    c = ask("Add to waiting queue? (1=Yes): ");
    if (c && qEnqueue(cu->id, cu->name, time(NULL))) printf("Added to waiting queue. Position: %d\n", qcount);
}
static void sEndUI(void)
{
    int id, bm;
    double m, amt;
    Session *s;
    sShowActive();
    if (!activeCount())
    {
        puts("No active sessions.");
        return;
    }
    id = geti("Session ID to end: ", 1, INT_MAX);
    s = findSess(id);
    if (!s || s->status)
    {
        puts("Active session not found.");
        return;
    }
    if (!ask("End session now? (1=Yes): "))
    {
        puts("Cancelled.");
        return;
    }
    s->end = time(NULL);
    amt = calc(s->start, s->end, s->rate, &m, &bm);
    s->mins = m;
    s->amt = amt;
    s->status = 1;
    tSet(s->tid, 0);
    s->payid = recordPay(s->id, s->cid, s->cname, s->end, amt);
    sSave();
    tSave();
    printf("\nSession #%d ended. %d billed minute(s).\n", s->id, bm);
    showBill(s->id);
    if (qcount && ask("Serve first waiting customer now? (1=Yes): ")) qServe();
}
static void sMenu(void)
{
    int c;
    do
    {
        clear();
        puts("=== SESSION MANAGEMENT ===");
        puts("1. Start session  2. End session  3. Active sessions  4. History  0. Back");
        c = geti("Choice: ", 0, 4);
        if (c == 1) sStartUI();
        else if (c == 2) sEndUI();
        else if (c == 3) sShowActive();
        else if (c == 4) sShowHistory();
        if (c) pause_();
    }
    while (c != 0);
}

/* ---------- payments ---------- */
static Payment *findPaySess(int sid)
{
    int i;
    for (i = 0; i < pcount; i++) if (pays[i].sid == sid) return &pays[i];
    return NULL;
}
static int recordPay(int sid, int cid, const char *nm, time_t when, double amt)
{
    Payment *p;
    if (pcount >= PAYN) return 0;
    p = &pays[pcount];
    memset(p, 0, sizeof(Payment));
    p->id = nextPid++;
    p->sid = sid;
    p->cid = cid;
    cp(p->cname, nm, CN);
    p->paid = when;
    p->amt = amt;
    cp(p->method, "Cash", 20);
    pcount++;
    pSave();
    return p->id;
}
static void showBill(int sid)
{
    Session *s = findSess(sid);
    Payment *p;
    char a[32], b[32], tl[CN];
    double m, amt;
    int bm, active;
    if (!s)
    {
        puts("Session not found.");
        return;
    }
    active = (s->status == 0);
    amt = active ? calc(s->start, time(NULL), s->rate, &m, &bm) : s->amt;
    if (!active)
    {
        m = s->mins;
        bm = (int)m;
        if (m > bm) bm++;
        if (bm < 1) bm = 1;
    }
    dt(s->start, a);
    dt(active ? time(NULL) : s->end, b);
    tLabel(s->tid, tl, CN);
    puts("");
    line(58);
    puts("                    CUSTOMER BILL");
    line(58);
    printf("Session   : %d\nCustomer  : #%d %s\nTerminal  : %s (ID %d)\n", s->id, s->cid, s->cname, tl, s->tid);
    printf("Start     : %s\nEnd       : %s%s\n", a, b, active ? " (running)" : "");
    printf("Time used : %.2f minute(s)\nBilled    : %d minute(s)\nRate      : %.2f Taka/hour\n", m, bm, s->rate);
    printf("Amount    : %.2f Taka\nStatus    : %s\n", amt, active ? "ACTIVE (estimated)" : "COMPLETED");
    p = findPaySess(sid);
    if (p)
    {
        dt(p->paid, a);
        printf("Payment   : #%d %s %s\n", p->id, p->method, a);
    }
    line(58);
}
static void pShowHistory(void)
{
    int i;
    char t[32];
    puts("\n--- Payment History ---");
    if (!pcount)
    {
        puts("No payments.");
        return;
    }
    line(86);
    printf("%-5s %-8s %-18s %-20s %-8s %9s\n", "PayID", "Session", "Customer", "Paid At", "Method", "Amount");
    line(86);
    for (i = pcount - 1; i >= 0; i--)
    {
        dt(pays[i].paid, t);
        printf("%-5d %-8d %-18.18s %-20s %-8s %9.2f\n", pays[i].id, pays[i].sid, pays[i].cname, t, pays[i].method, pays[i].amt);
    }
    line(86);
}
static void pMenu(void)
{
    int c;
    do
    {
        clear();
        puts("=== BILLING AND PAYMENTS ===");
        puts("1. Rate chart  2. View bill  3. Payment history  0. Back");
        c = geti("Choice: ", 0, 3);
        if (c == 1)
        {
            printf("\nDefault rate: %.2f Taka/hour. Part minute = full minute.\n\n", RATE);
            tShow(0);
        }
        else if (c == 2) showBill(geti("Session ID: ", 1, INT_MAX));
        else if (c == 3) pShowHistory();
        if (c) pause_();
    }
    while (c != 0);
}

/* ---------- waiting queue (circular queue, first come first served) ---------- */
static int qHas(int cid)
{
    int i;
    for (i = 0; i < qcount; i++) if (queue[(qf + i) % QN].cid == cid) return 1;
    return 0;
}
static int qEnqueue(int cid, const char *nm, time_t t)
{
    Wait *w;
    if (qcount >= QN || qHas(cid)) return 0;
    qr = (qr + 1) % QN;
    w = &queue[qr];
    w->cid = cid;
    cp(w->cname, nm, CN);
    w->joined = t;
    qcount++;
    qSave();
    return 1;
}
static int qRemove(int cid)
{
    Wait temp[QN];
    int i, n = 0, found = 0;
    for (i = 0; i < qcount; i++)
    {
        int x = (qf + i) % QN;
        if (queue[x].cid == cid)
        {
            found = 1;
            continue;
        }
        temp[n++] = queue[x];
    }
    if (!found) return 0;
    for (i = 0; i < n; i++) queue[i] = temp[i];
    qf = 0;
    qr = n - 1;
    qcount = n;
    qSave();
    return 1;
}
static void qPrune(void)
{
    Wait temp[QN];
    int i, n = 0, removed = 0;
    for (i = 0; i < qcount; i++)
    {
        int x = (qf + i) % QN;
        if (!cFind(queue[x].cid) || activeC(queue[x].cid))
        {
            removed++;
            continue;
        }
        temp[n++] = queue[x];
    }
    if (!removed) return;
    for (i = 0; i < n; i++) queue[i] = temp[i];
    qf = 0;
    qr = n - 1;
    qcount = n;
    qSave();
}
static void qShow(void)
{
    int i;
    time_t now = time(NULL);
    char t[32];
    puts("\n--- Waiting Queue (FCFS) ---");
    if (!qcount)
    {
        puts("Queue is empty.");
        return;
    }
    line(80);
    printf("%-4s %-6s %-22s %-20s %-10s\n", "Pos", "Cust", "Customer", "Joined", "Waiting");
    line(80);
    for (i = 0; i < qcount; i++)
    {
        Wait *w = &queue[(qf + i) % QN];
        double m = difftime(now, w->joined) / 60.0;
        dt(w->joined, t);
        if (m < 0) m = 0;
        printf("%-4d %-6d %-22.22s %-20s %7.1f min\n", i + 1, w->cid, w->cname, t, m);
    }
    line(80);
    printf("Waiting: %d\n", qcount);
}
static int qServe(void)
{
    Wait w;
    Customer *c;
    int r;
    if (!qcount)
    {
        puts("Queue is empty.");
        return -1;
    }
    if (!tAvail())
    {
        puts("No free terminal.");
        return 0;
    }
    for (;;)
    {
        int x = qf;
        w = queue[x];
        c = cFind(w.cid);
        if (!c)
        {
            qf = (qf + 1) % QN;
            qcount--;
            qSave();
            continue;
        }
        if (activeC(w.cid))
        {
            qf = (qf + 1) % QN;
            qcount--;
            qSave();
            continue;
        }
        r = startSess(w.cid);
        if (r > 0)
        {
            qf = (qf + 1) % QN;
            qcount--;
            if (!qcount)
            {
                qf = 0;
                qr = -1;
            }
            qSave();
            printf("Served waiting customer #%d %s. New session: %d\n", w.cid, w.cname, r);
            return r;
        }
        if (r == 0) return 0;
        if (r == -3) return -3;
    }
}
static void qMenu(void)
{
    int c, id;
    Customer *cu;
    do
    {
        clear();
        puts("=== WAITING QUEUE ===");
        puts("1. Show  2. Add customer  3. Serve next  4. Remove  0. Back");
        c = geti("Choice: ", 0, 4);
        if (c == 1) qShow();
        else if (c == 2)
        {
            id = geti("Customer ID: ", 1, INT_MAX);
            cu = cFind(id);
            if (!cu) puts("Not found.");
            else if (activeC(id)) puts("Customer already in a session.");
            else if (qHas(id)) puts("Already waiting.");
            else if (tAvail()) puts("A terminal is free. Start a session instead.");
            else if (qEnqueue(id, cu->name, time(NULL))) printf("Added. Position: %d\n", qcount);
            else puts("Queue full.");
        }
        else if (c == 3) qServe();
        else if (c == 4)
        {
            id = geti("Customer ID: ", 1, INT_MAX);
            if (!qRemove(id)) puts("Not in queue.");
        }
        if (c) pause_();
    }
    while (c != 0);
}

/* ---------- manual merge sort (used before binary search) ---------- */
static void msort(void *base, void *tmp, int n, size_t sz, int (*cmp)(const void *, const void *))
{
    int m, i, j, k;
    char *a = (char *)base, *t = (char *)tmp;
    if (n < 2) return;
    m = n / 2;
    msort(a, t, m, sz, cmp);
    msort(a + (size_t)m * sz, t, n - m, sz, cmp);
    i = 0;
    j = m;
    k = 0;
    while (i < m && j < n)
    {
        if (cmp(a + (size_t)i * sz, a + (size_t)j * sz) <= 0)
        {
            memcpy(t + (size_t)k * sz, a + (size_t)i * sz, sz);
            i++;
        }
        else
        {
            memcpy(t + (size_t)k * sz, a + (size_t)j * sz, sz);
            j++;
        }
        k++;
    }
    while (i < m)
    {
        memcpy(t + (size_t)k * sz, a + (size_t)i * sz, sz);
        i++;
        k++;
    }
    while (j < n)
    {
        memcpy(t + (size_t)k * sz, a + (size_t)j * sz, sz);
        j++;
        k++;
    }
    memcpy(base, t, (size_t)n * sz);
}
static int cmpCid(const void *a, const void *b)
{
    return ((const Customer *)a)->id - ((const Customer *)b)->id;
}
static int cmpSid(const void *a, const void *b)
{
    return ((const Session *)a)->id - ((const Session *)b)->id;
}
static Customer *buildC(int *n)
{
    Customer *a, *c;
    int i = 0;
    *n = cCount();
    if (!*n) return NULL;
    a = (Customer *)malloc((size_t)*n * sizeof(Customer));
    if (!a)
    {
        *n = 0;
        return NULL;
    }
    for (c = chead; c; c = c->next) a[i++] = *c;
    *n = i;
    return a;
}
static Session *buildS(int *n)
{
    Session *a;
    *n = scount;
    if (!*n) return NULL;
    a = (Session *)malloc((size_t)scount * sizeof(Session));
    if (!a)
    {
        *n = 0;
        return NULL;
    }
    memcpy(a, sess, (size_t)scount * sizeof(Session));
    return a;
}
/* Binary search works only on an array already sorted by ID. */
static int binC(Customer *a, int n, int id)
{
    int l = 0, r = n - 1, m;
    while (l <= r)
    {
        m = l + (r - l) / 2;
        if (a[m].id == id) return m;
        if (a[m].id < id) l = m + 1;
        else r = m - 1;
    }
    return -1;
}
static int binS(Session *a, int n, int id)
{
    int l = 0, r = n - 1, m;
    while (l <= r)
    {
        m = l + (r - l) / 2;
        if (a[m].id == id) return m;
        if (a[m].id < id) l = m + 1;
        else r = m - 1;
    }
    return -1;
}
static void searchMenu(void)
{
    int c;
    do
    {
        clear();
        puts("=== SEARCH RECORDS ===");
        puts("1. Customer by name  2. Customer by ID  3. Customer by phone");
        puts("4. Customer by ID (sorted)  5. Terminal by ID  6. Session by ID (sorted)  0. Back");
        c = geti("Choice: ", 0, 6);
        if (c == 1 || c == 3)
        {
            char q[CN];
            Customer *x;
            int n = 0;
            getstr(c == 1 ? "Name: " : "Phone: ", q, sizeof q);
            line(100);
            printf("%-5s %-24s %-16s %-24s %-28s\n", "ID", "Name", "Phone", "Email", "Address");
            line(100);
            for (x = chead; x; x = x->next) if (hasText(c == 1 ? x->name : x->phone, q))
                {
                    printf("%-5d %-24.24s %-16.16s %-24.24s %-28.28s\n", x->id, x->name, x->phone, x->email, x->addr);
                    n++;
                }
            line(100);
            printf("Matches: %d\n", n);
        }
        else if (c == 2)
        {
            Customer *x = cFind(geti("Customer ID: ", 1, INT_MAX));
            if (!x) puts("Not found.");
            else
            {
                line(100);
                printf("%-5s %-24s %-16s %-24s %-28s\n", "ID", "Name", "Phone", "Email", "Address");
                line(100);
                printf("%-5d %-24.24s %-16.16s %-24.24s %-28.28s\n", x->id, x->name, x->phone, x->email, x->addr);
                line(100);
            }
        }
        else if (c == 4)
        {
            int n, id = geti("Customer ID: ", 1, INT_MAX), k;
            Customer *a = buildC(&n), *t = (Customer *)malloc((size_t)n * sizeof(Customer));
            if (!a) puts("No customers.");
            else
            {
                msort(a, t, n, sizeof(Customer), cmpCid);
                k = binC(a, n, id);
                if (k < 0) puts("Not found.");
                else
                {
                    line(100);
                    printf("%-5s %-24s %-16s %-24s %-28s\n", "ID", "Name", "Phone", "Email", "Address");
                    line(100);
                    printf("%-5d %-24.24s %-16.16s %-24.24s %-28.28s\n", a[k].id, a[k].name, a[k].phone, a[k].email, a[k].addr);
                    line(100);
                }
                free(a);
                free(t);
            }
        }
        else if (c == 5)
        {
            Terminal *x = tFind(geti("Terminal ID: ", 1, INT_MAX));
            if (!x) puts("Not found.");
            else
            {
                line(78);
                printf("%-5s %-26s %-11s %-10s %-12s\n", "ID", "Terminal", "Status", "Rate/hr", "Session");
                line(78);
                printf("%-5d %-26.26s %-11s %-10.2f %-12d\n", x->id, x->name, x->status ? "Busy" : "Available", x->rate, x->sid);
                line(78);
            }
        }
        else if (c == 6)
        {
            int n, id = geti("Session ID: ", 1, INT_MAX), k;
            Session *a = buildS(&n), *t = (Session *)malloc((size_t)n * sizeof(Session));
            if (!a) puts("No sessions.");
            else
            {
                msort(a, t, n, sizeof(Session), cmpSid);
                k = binS(a, n, id);
                if (k < 0) puts("Not found.");
                else
                {
                    char x[32], y[32];
                    dt(a[k].start, x);
                    dt(a[k].end, y);
                    line(102);
                    printf("%-5s %-18s %-6s %-20s %-20s %9s\n", "ID", "Customer", "Term", "Start", "End", "Amount");
                    line(102);
                    printf("%-5d %-18.18s %-6d %-20s %-20s %9.2f\n", a[k].id, a[k].cname, a[k].tid, x, y, a[k].amt);
                    line(102);
                }
                free(a);
                free(t);
            }
        }
        if (c) pause_();
    }
    while (c != 0);
}
/* ---------- main ---------- */
static void loadAll(void)
{
    cLoad();
    tLoad();
    sLoad();
    pLoad();
    qLoad();
    if (!tcount) tInit();
    sReconcile();
    qPrune();
}
static void saveAll(void)
{
    cSave();
    tSave();
    sSave();
    pSave();
    qSave();
}
static void mainMenu(void)
{
    line(64);
    puts("                CYBER MANAGEMENT SYSTEM");
    puts("     A Console-Based System for Cyber Cafe Management");
    puts("                   Algorithm Lab Project");
    line(64);
    puts("1. Customer   2. Terminal   3. Session");
    puts("4. Billing    5. Search     6. Waiting Queue");
    puts("0. Exit");
    line(64);
    printf("Customers: %d | Terminals: %d free/%d | Active: %d | Waiting: %d | Payments: %d\n",
           cCount(), tAvailCount(), tcount, activeCount(), qcount, pcount);
    line(64);
}
int main(void)
{
    int c;
    loadAll();
    for (;;)
    {
        clear();
        mainMenu();
        c = geti("Choice: ", 0, 6);
        if (!c)
        {
            if (ask("Exit? (1=Yes): ")) break;
            else continue;
        }
        if (c == 1) cMenu();
        else if (c == 2) tMenu();
        else if (c == 3) sMenu();
        else if (c == 4) pMenu();
        else if (c == 5) searchMenu();
        else if (c == 6) qMenu();
    }
    saveAll();
    puts("\nThank you for using Cyber Management System.");
    return 0;
}
