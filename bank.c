#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define MAX_ACCOUNTS 100
const char *FILENAME = "bankdata.dat";

// ---------------- DATA STRUCTURES ----------------
struct Account {
    int accNo;
    char name[50];
    float balance;
    int pin;
    int status;   // 1 = Active, 0 = Closed
};

struct Account acc[MAX_ACCOUNTS];
int count = 0;

// ---------------- GUI WIDGETS (GLOBAL) ----------------
GtkWidget *window;
GtkWidget *stack;

// Inputs
GtkWidget *entry_c_acc, *entry_c_name, *entry_c_bal, *entry_c_pin;
GtkWidget *entry_t_acc, *entry_t_pin, *entry_t_amt, *lbl_t_result;
GtkWidget *entry_tr_sender, *entry_tr_pin, *entry_tr_recv, *entry_tr_amt;
GtkWidget *entry_d_acc, *entry_d_pin;
GtkWidget *txt_all_accounts;

// ---------------- FILE OPERATIONS ----------------
void saveToFile() {
    FILE *fp = fopen(FILENAME, "wb");
    if(fp) {
        fwrite(&count, sizeof(int), 1, fp);
        fwrite(acc, sizeof(struct Account), count, fp);
        fclose(fp);
    }
}

void loadFromFile() {
    FILE *fp = fopen(FILENAME, "rb");
    if(fp) {
        if(fread(&count, sizeof(int), 1, fp) != 1) count = 0;
        fread(acc, sizeof(struct Account), count, fp);
        fclose(fp);
    }
}

int searchAccount(int accNo) {
    for(int i = 0; i < count; i++) {
        if(acc[i].accNo == accNo && acc[i].status == 1) {
            return i;
        }
    }
    return -1;
}

// ---------------- HELPER FUNCTIONS ----------------
void show_msg(const char *msg, GtkMessageType type) {
    GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                                               GTK_DIALOG_MODAL, type, GTK_BUTTONS_OK, "%s", msg);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

// ---------------- CALLBACKS ----------------

// 1. Create
void on_create_confirm(GtkWidget *widget, gpointer data) {
    const char *a_txt = gtk_entry_get_text(GTK_ENTRY(entry_c_acc));
    const char *n_txt = gtk_entry_get_text(GTK_ENTRY(entry_c_name));
    const char *b_txt = gtk_entry_get_text(GTK_ENTRY(entry_c_bal));
    const char *p_txt = gtk_entry_get_text(GTK_ENTRY(entry_c_pin));

    if(strlen(a_txt)==0 || strlen(n_txt)==0 || strlen(b_txt)==0 || strlen(p_txt)==0) {
         show_msg("All fields required!", GTK_MESSAGE_WARNING); return;
    }

    int ano = atoi(a_txt);
    if(searchAccount(ano) != -1) { show_msg("Account exists!", GTK_MESSAGE_ERROR); return; }

    acc[count].accNo = ano;
    strcpy(acc[count].name, n_txt);
    acc[count].balance = atof(b_txt);
    acc[count].pin = atoi(p_txt);
    acc[count].status = 1;
    count++;
    saveToFile();
    show_msg("Account Created!", GTK_MESSAGE_INFO);

    // Clear fields
    gtk_entry_set_text(GTK_ENTRY(entry_c_acc), "");
    gtk_entry_set_text(GTK_ENTRY(entry_c_name), "");
    gtk_entry_set_text(GTK_ENTRY(entry_c_bal), "");
    gtk_entry_set_text(GTK_ENTRY(entry_c_pin), "");
}

// 2. Transaction
void on_transaction_confirm(GtkWidget *widget, gpointer type_ptr) {
    int type = GPOINTER_TO_INT(type_ptr);
    int ano = atoi(gtk_entry_get_text(GTK_ENTRY(entry_t_acc)));
    int pin = atoi(gtk_entry_get_text(GTK_ENTRY(entry_t_pin)));
    float amt = atof(gtk_entry_get_text(GTK_ENTRY(entry_t_amt)));

    int idx = searchAccount(ano);
    if(idx == -1) { show_msg("Account Not Found!", GTK_MESSAGE_ERROR); return; }
    if(acc[idx].pin != pin) { show_msg("Incorrect PIN!", GTK_MESSAGE_ERROR); return; }

    if(type == 1) { // Deposit
        acc[idx].balance += amt;
        show_msg("Deposit Successful!", GTK_MESSAGE_INFO);
    } else if (type == 2) { // Withdraw
        if(amt > acc[idx].balance) { show_msg("Insufficient Funds", GTK_MESSAGE_ERROR); return; }
        acc[idx].balance -= amt;
        show_msg("Withdrawal Successful!", GTK_MESSAGE_INFO);
    }

    char buf[100];
    sprintf(buf, "Current Balance: $%.2f", acc[idx].balance);
    gtk_label_set_text(GTK_LABEL(lbl_t_result), buf);
    saveToFile();

    // Reset amount field for convenience
    gtk_entry_set_text(GTK_ENTRY(entry_t_amt), "");
}

// 3. Transfer
void on_transfer_confirm(GtkWidget *widget, gpointer data) {
    int s_acc = atoi(gtk_entry_get_text(GTK_ENTRY(entry_tr_sender)));
    int s_pin = atoi(gtk_entry_get_text(GTK_ENTRY(entry_tr_pin)));
    int r_acc = atoi(gtk_entry_get_text(GTK_ENTRY(entry_tr_recv)));
    float amt = atof(gtk_entry_get_text(GTK_ENTRY(entry_tr_amt)));

    int s_idx = searchAccount(s_acc);
    int r_idx = searchAccount(r_acc);

    if(s_idx == -1 || r_idx == -1) { show_msg("Invalid Account(s)", GTK_MESSAGE_ERROR); return; }
    if(acc[s_idx].pin != s_pin) { show_msg("Wrong PIN", GTK_MESSAGE_ERROR); return; }
    if(amt > acc[s_idx].balance) { show_msg("Insufficient Balance", GTK_MESSAGE_ERROR); return; }

    acc[s_idx].balance -= amt;
    acc[r_idx].balance += amt;
    saveToFile();
    show_msg("Transfer Complete!", GTK_MESSAGE_INFO);

    // Clear amount
    gtk_entry_set_text(GTK_ENTRY(entry_tr_amt), "");
}

// 4. Delete Account (UPDATED)
void on_delete_confirm(GtkWidget *widget, gpointer data) {
    const char *a_txt = gtk_entry_get_text(GTK_ENTRY(entry_d_acc));
    const char *p_txt = gtk_entry_get_text(GTK_ENTRY(entry_d_pin));

    if(strlen(a_txt) == 0 || strlen(p_txt) == 0) {
        show_msg("Enter Account No and PIN", GTK_MESSAGE_WARNING); return;
    }

    int ano = atoi(a_txt);
    int pin = atoi(p_txt);
    int idx = searchAccount(ano);

    if(idx == -1) {
        show_msg("Account not found!", GTK_MESSAGE_ERROR);
        // Reset on error
        gtk_entry_set_text(GTK_ENTRY(entry_d_acc), "");
        gtk_entry_set_text(GTK_ENTRY(entry_d_pin), "");
        return;
    }
    if(acc[idx].pin != pin) {
        show_msg("Incorrect PIN!", GTK_MESSAGE_ERROR);
        gtk_entry_set_text(GTK_ENTRY(entry_d_pin), ""); // Clear just PIN
        return;
    }

    // CHECK BALANCE
    if(acc[idx].balance > 0) {
        char err_msg[200];
        sprintf(err_msg, "Account has balance $%.2f.\nPlease withdraw/transfer funds to 0 first.", acc[idx].balance);
        show_msg(err_msg, GTK_MESSAGE_WARNING);

        // RESET INPUTS SO USER CAN GO TO TRANSFER TAB
        gtk_entry_set_text(GTK_ENTRY(entry_d_acc), "");
        gtk_entry_set_text(GTK_ENTRY(entry_d_pin), "");
        return;
    }

    acc[idx].status = 0;
    saveToFile();
    show_msg("Account Deleted Successfully.", GTK_MESSAGE_INFO);

    // Reset inputs on success
    gtk_entry_set_text(GTK_ENTRY(entry_d_acc), "");
    gtk_entry_set_text(GTK_ENTRY(entry_d_pin), "");
}

// 5. Refresh List
void refresh_list_view() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(txt_all_accounts));
    gtk_text_buffer_set_text(buffer, "", -1);

    char line[200];
    sprintf(line, "%-10s %-20s %-15s\n", "ACC NO", "NAME", "BALANCE");
    gtk_text_buffer_insert_at_cursor(buffer, line, -1);
    gtk_text_buffer_insert_at_cursor(buffer, "----------------------------------------\n", -1);

    for(int i=0; i<count; i++) {
        if(acc[i].status == 1) {
            sprintf(line, "%-10d %-20s $%-15.2f\n", acc[i].accNo, acc[i].name, acc[i].balance);
            gtk_text_buffer_insert_at_cursor(buffer, line, -1);
        }
    }
}

// ---------------- PAGE BUILDERS ----------------

GtkWidget* create_page_welcome() {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_widget_set_valign(box, GTK_ALIGN_CENTER);
    GtkWidget *lbl = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl), "<span size='xx-large' weight='bold'>Welcome to\nC-Bank System</span>");
    gtk_box_pack_start(GTK_BOX(box), lbl, TRUE, TRUE, 0);
    return box;
}

GtkWidget* create_page_create() {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 40);
    GtkWidget *lbl = gtk_label_new("CREATE ACCOUNT");
    entry_c_acc = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_c_acc), "Account Number");
    entry_c_name = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_c_name), "Full Name");
    entry_c_bal = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_c_bal), "Initial Deposit");
    entry_c_pin = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_c_pin), "Set PIN");
    gtk_entry_set_visibility(GTK_ENTRY(entry_c_pin), FALSE);
    GtkWidget *btn = gtk_button_new_with_label("Create");
    g_signal_connect(btn, "clicked", G_CALLBACK(on_create_confirm), NULL);
    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), entry_c_acc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_c_name, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_c_bal, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_c_pin, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), btn, FALSE, FALSE, 20);
    return box;
}

GtkWidget* create_page_trans() {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 40);
    GtkWidget *lbl = gtk_label_new("TRANSACTIONS");
    entry_t_acc = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_t_acc), "Account Number");
    entry_t_pin = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_t_pin), "PIN");
    gtk_entry_set_visibility(GTK_ENTRY(entry_t_pin), FALSE);
    entry_t_amt = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_t_amt), "Amount");
    lbl_t_result = gtk_label_new("");

    GtkWidget *btn_box = gtk_button_box_new(GTK_ORIENTATION_HORIZONTAL);
    GtkWidget *btn_d = gtk_button_new_with_label("Deposit");
    GtkWidget *btn_w = gtk_button_new_with_label("Withdraw");
    GtkWidget *btn_b = gtk_button_new_with_label("Balance");
    g_signal_connect(btn_d, "clicked", G_CALLBACK(on_transaction_confirm), GINT_TO_POINTER(1));
    g_signal_connect(btn_w, "clicked", G_CALLBACK(on_transaction_confirm), GINT_TO_POINTER(2));
    g_signal_connect(btn_b, "clicked", G_CALLBACK(on_transaction_confirm), GINT_TO_POINTER(3));

    gtk_container_add(GTK_CONTAINER(btn_box), btn_d);
    gtk_container_add(GTK_CONTAINER(btn_box), btn_w);
    gtk_container_add(GTK_CONTAINER(btn_box), btn_b);

    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), entry_t_acc, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_t_pin, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_t_amt, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), btn_box, FALSE, FALSE, 20);
    gtk_box_pack_start(GTK_BOX(box), lbl_t_result, FALSE, FALSE, 10);
    return box;
}

GtkWidget* create_page_transfer() {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 40);
    GtkWidget *lbl = gtk_label_new("TRANSFER MONEY");
    entry_tr_sender = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_tr_sender), "From Account");
    entry_tr_pin = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_tr_pin), "PIN");
    gtk_entry_set_visibility(GTK_ENTRY(entry_tr_pin), FALSE);
    entry_tr_recv = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_tr_recv), "To Account");
    entry_tr_amt = gtk_entry_new(); gtk_entry_set_placeholder_text(GTK_ENTRY(entry_tr_amt), "Amount");
    GtkWidget *btn = gtk_button_new_with_label("Transfer");
    g_signal_connect(btn, "clicked", G_CALLBACK(on_transfer_confirm), NULL);
    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), entry_tr_sender, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_tr_pin, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_tr_recv, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), entry_tr_amt, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), btn, FALSE, FALSE, 20);
    return box;
}

GtkWidget* create_page_delete() {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 40);

    GtkWidget *lbl = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lbl), "<span fgcolor='red' weight='bold'>DELETE ACCOUNT</span>");

    entry_d_acc = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_d_acc), "Account Number to Delete");

    entry_d_pin = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(entry_d_pin), "Confirm PIN");
    gtk_entry_set_visibility(GTK_ENTRY(entry_d_pin), FALSE);

    GtkWidget *btn = gtk_button_new_with_label("Delete Permanently");
    g_signal_connect(btn, "clicked", G_CALLBACK(on_delete_confirm), NULL);

    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 20);
    gtk_box_pack_start(GTK_BOX(box), entry_d_acc, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), entry_d_pin, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(box), btn, FALSE, FALSE, 20);

    return box;
}

GtkWidget* create_page_list() {
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 20);
    GtkWidget *lbl = gtk_label_new("ALL ACCOUNTS");
    txt_all_accounts = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(txt_all_accounts), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(txt_all_accounts), TRUE);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), txt_all_accounts);
    gtk_widget_set_size_request(scroll, 300, 300);
    GtkWidget *btn = gtk_button_new_with_label("Refresh List");
    g_signal_connect(btn, "clicked", G_CALLBACK(refresh_list_view), NULL);
    gtk_box_pack_start(GTK_BOX(box), lbl, FALSE, FALSE, 10);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), btn, FALSE, FALSE, 10);
    return box;
}

// ---------------- NAVIGATION ----------------
void change_page(GtkWidget *widget, gpointer page_name) {
    gtk_stack_set_visible_child_name(GTK_STACK(stack), (const char*)page_name);
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    loadFromFile();

    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Bank Management System");
    gtk_window_set_default_size(GTK_WINDOW(window), 850, 500);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_container_add(GTK_CONTAINER(window), hbox);

    // Sidebar
    GtkWidget *sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_size_request(sidebar, 200, -1);

    GtkCssProvider *provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(provider,
        "box { background-color: #2c3e50; } "
        "button { color: white; background: transparent; border: none; padding: 12px; text-align: left; } "
        "button:hover { background: #34495e; }", -1, NULL);

    GtkStyleContext *context = gtk_widget_get_style_context(sidebar);
    gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

    // Menu Items
    const char *labels[] = {"Home", "Create Account", "Transactions", "Transfer", "Delete Account", "All Accounts"};
    const char *pages[] = {"welcome", "create", "trans", "transfer", "delete", "list"};

    for(int i=0; i<6; i++) {
        GtkWidget *btn = gtk_button_new_with_label(labels[i]);
        g_signal_connect(btn, "clicked", G_CALLBACK(change_page), (gpointer)pages[i]);
        gtk_box_pack_start(GTK_BOX(sidebar), btn, FALSE, FALSE, 2);

        GtkStyleContext *btn_ctx = gtk_widget_get_style_context(btn);
        gtk_style_context_add_provider(btn_ctx, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
    }

    // Content Stack
    stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);

    gtk_stack_add_named(GTK_STACK(stack), create_page_welcome(), "welcome");
    gtk_stack_add_named(GTK_STACK(stack), create_page_create(), "create");
    gtk_stack_add_named(GTK_STACK(stack), create_page_trans(), "trans");
    gtk_stack_add_named(GTK_STACK(stack), create_page_transfer(), "transfer");
    gtk_stack_add_named(GTK_STACK(stack), create_page_delete(), "delete");
    gtk_stack_add_named(GTK_STACK(stack), create_page_list(), "list");

    gtk_box_pack_start(GTK_BOX(hbox), sidebar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox), stack, TRUE, TRUE, 0);

    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}
