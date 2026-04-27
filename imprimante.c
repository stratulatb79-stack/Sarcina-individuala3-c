#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Structura pentru document
typedef struct Document {
    int id;
    char *name;
    int total_rows;
    int rows_left;
    struct Document *next;
} Document;

// Structura pentru imprimanta
typedef struct Printer {
    int id;
    int time_per_row;      // timpul necesar pentru tiparirea unui rand
    int time_left;         // timpul ramas pentru finalizarea randului curent
    Document *current_doc; // documentul aflat in curs de tiparire
    struct Printer *next;
} Printer;

// Functie pentru initializarea listei de imprimante
void init_printers(Printer **head, int num_printers, int times[]) {
    Printer *tail = NULL;
    for (int i = 0; i < num_printers; i++) {
        Printer *p = (Printer*)malloc(sizeof(Printer));
        p->id = i;
        p->time_per_row = times[i];
        p->time_left = 0;
        p->current_doc = NULL;
        p->next = NULL;
        if (*head == NULL) {
            *head = p;
            tail = p;
        } else {
            tail->next = p;
            tail = p;
        }
    }
}

// Functie pentru adaugarea unui document in coada (la sfarsit)
void add_document(Document **head, int id, const char *name, int rows) {
    Document *new_doc = (Document*)malloc(sizeof(Document));
    new_doc->id = id;
    new_doc->name = (char*)malloc(strlen(name) + 1);
    strcpy(new_doc->name, name);
    new_doc->total_rows = rows;
    new_doc->rows_left = rows;
    new_doc->next = NULL;
    
    if (*head == NULL) {
        *head = new_doc;
    } else {
        Document *temp = *head;
        while (temp->next != NULL)
            temp = temp->next;
        temp->next = new_doc;
    }
}

// Functie pentru a determina daca o imprimanta este libera
int is_printer_idle(Printer *p) {
    return p->current_doc == NULL;
}

// Functie pentru distribuirea documentelor catre imprimantele libere
// Se respecta ordinea FIFO a documentelor, iar documentele sunt alocate
// celor mai rapide imprimante disponibile (time_per_row minim)
int assign_documents(Printer *printer_head, Document **queue_head) {
    if (*queue_head == NULL) return 0;
    
    // Numaram imprimantele libere
    int count = 0;
    for (Printer *p = printer_head; p != NULL; p = p->next)
        if (is_printer_idle(p))
            count++;
    if (count == 0) return 0;
    
    // Colectam imprimantele libere intr-un vector pentru a le sorta
    Printer **idle = (Printer**)malloc(count * sizeof(Printer*));
    int idx = 0;
    for (Printer *p = printer_head; p != NULL; p = p->next)
        if (is_printer_idle(p))
            idle[idx++] = p;
    
    // Sortare crescatoare dupa time_per_row (cele mai rapide primele)
    for (int i = 0; i < count - 1; i++) {
        for (int j = i + 1; j < count; j++) {
            if (idle[i]->time_per_row > idle[j]->time_per_row) {
                Printer *tmp = idle[i];
                idle[i] = idle[j];
                idle[j] = tmp;
            }
        }
    }
    
    // --- DEBUG: afisare atribuire ---
    printf("Atribuire: ");
    // Alocam documente (FIFO) imprimantelor sortate
    int assigned = 0;
    for (int i = 0; i < count && *queue_head != NULL; i++) {
        // Afisam perechea (document -> imprimanta)
        printf("Doc%d -> Printer%d (timp=%d)  ", (*queue_head)->id, idle[i]->id, idle[i]->time_per_row);
        
        // Scoatem primul document din coada
        Document *doc = *queue_head;
        *queue_head = doc->next;
        
        // Atribuim documentul imprimantei
        Printer *p = idle[i];
        p->current_doc = doc;
        p->time_left = p->time_per_row; // incepe tiparirea primului rand
        assigned++;
    }
    printf("\n");
    // --- sfarsit debug ---
    
    free(idle);
    return assigned;
}

// Functie pentru actualizarea starii imprimantelor si a documentelor
// Simuleaza o unitate de timp
void simulate_time_unit(Printer *printer_head) {
    for (Printer *p = printer_head; p != NULL; p = p->next) {
        if (p->current_doc != NULL) {
            if (p->time_left > 0) {
                p->time_left--;
            }
            // Daca a expirat timpul pentru randul curent
            if (p->time_left == 0 && p->current_doc != NULL) {
                // S-a terminat tiparirea unui rand
                p->current_doc->rows_left--;
                // Verificam daca documentul s-a terminat
                if (p->current_doc->rows_left == 0) {
                    // Document finalizat: eliberam memoria
                    free(p->current_doc->name);
                    free(p->current_doc);
                    p->current_doc = NULL;
                } else {
                    // Incepe urmatorul rand
                    p->time_left = p->time_per_row;
                }
            }
        }
    }
}

// Afiseaza starea curenta a cozii si a imprimantelor
void print_status(Printer *printer_head, Document *queue_head) {
    printf("\n=== Starea sistemului ===\n");
    // Afisare imprimante
    printf("Imprimante:\n");
    for (Printer *p = printer_head; p != NULL; p = p->next) {
        printf("  Printer %d (timp/rand=%d): ", p->id, p->time_per_row);
        if (p->current_doc != NULL) {
            printf("tipareste doc.%d '%s' (randuri ramase=%d, timp ramas rand=%d)\n",
                   p->current_doc->id, p->current_doc->name,
                   p->current_doc->rows_left, p->time_left);
        } else {
            printf("libera\n");
        }
    }
    // Afisare coada
    printf("Coada de tiparire (FIFO):\n");
    if (queue_head == NULL) {
        printf("  (goala)\n");
    } else {
        int pos = 1;
        for (Document *d = queue_head; d != NULL; d = d->next) {
            printf("  %d. Doc.%d '%s' (randuri=%d)\n",
                   pos++, d->id, d->name, d->rows_left);
        }
    }
    printf("========================\n");
}

// Functie pentru eliberarea intregii memorii
void free_all(Printer *printer_head, Document *queue_head) {
    // Eliberare coada documente
    while (queue_head != NULL) {
        Document *tmp = queue_head;
        queue_head = queue_head->next;
        free(tmp->name);
        free(tmp);
    }
    // Eliberare imprimante (si documentele in curs)
    while (printer_head != NULL) {
        Printer *tmp = printer_head;
        printer_head = printer_head->next;
        if (tmp->current_doc != NULL) {
            free(tmp->current_doc->name);
            free(tmp->current_doc);
        }
        free(tmp);
    }
}

// Bonus: Anularea unui document (dupa id)
// Returneaza 1 daca s-a anulat, 0 altfel
int cancel_document(Printer *printer_head, Document **queue_head, int doc_id) {
    // Verificam daca documentul este in curs de tiparire la vreo imprimanta
    for (Printer *p = printer_head; p != NULL; p = p->next) {
        if (p->current_doc != NULL && p->current_doc->id == doc_id) {
            // Oprim tiparirea si eliberam documentul
            free(p->current_doc->name);
            free(p->current_doc);
            p->current_doc = NULL;
            p->time_left = 0;
            printf("Documentul %d a fost anulat (era in curs de tiparire la printerul %d).\n",
                   doc_id, p->id);
            return 1;
        }
    }
    
    // Cautam in coada
    Document *prev = NULL;
    Document *curr = *queue_head;
    while (curr != NULL && curr->id != doc_id) {
        prev = curr;
        curr = curr->next;
    }
    if (curr != NULL) {
        if (prev == NULL) { // primul element
            *queue_head = curr->next;
        } else {
            prev->next = curr->next;
        }
        free(curr->name);
        free(curr);
        printf("Documentul %d a fost anulat (era in asteptare in coada).\n", doc_id);
        return 1;
    }
    printf("Documentul %d nu a fost gasit.\n", doc_id);
    return 0;
}

// Bonus: Adaugare imprimanta noua in sistem
void add_printer(Printer **head, int id, int time_per_row) {
    Printer *new_p = (Printer*)malloc(sizeof(Printer));
    new_p->id = id;
    new_p->time_per_row = time_per_row;
    new_p->time_left = 0;
    new_p->current_doc = NULL;
    new_p->next = *head;
    *head = new_p;
    printf("Imprimanta %d (timp/rand=%d) a fost adaugata.\n", id, time_per_row);
}

// Bonus: Eliminare imprimanta (doar daca este libera)
// Returneaza 1 daca s-a eliminat, 0 altfel
int remove_printer(Printer **head, int id) {
    Printer *prev = NULL;
    Printer *curr = *head;
    while (curr != NULL && curr->id != id) {
        prev = curr;
        curr = curr->next;
    }
    if (curr == NULL) {
        printf("Imprimanta %d nu exista.\n", id);
        return 0;
    }
    if (curr->current_doc != NULL) {
        printf("Nu se poate elimina imprimanta %d - este ocupata.\n", id);
        return 0;
    }
    if (prev == NULL) {
        *head = curr->next;
    } else {
        prev->next = curr->next;
    }
    free(curr);
    printf("Imprimanta %d a fost eliminata.\n", id);
    return 1;
}

// Functia principala de simulare
void run_simulation(Printer *printer_head, Document **queue_head, int max_steps) {
    int step = 0;
    print_status(printer_head, *queue_head);
    
    // Initial, atribuim documente imprimantelor libere
    assign_documents(printer_head, queue_head);
    print_status(printer_head, *queue_head);
    
    while (step < max_steps) {
        // Simulam o unitate de timp
        simulate_time_unit(printer_head);
        step++;
        
        // Distribuim documentele catre imprimantele care au devenit libere
        assign_documents(printer_head, queue_head);
        
        // Afisam starea la fiecare 2 unitati de timp (pentru a nu fi prea verbose)
        if (step % 2 == 0 || step == max_steps) {
            printf("\n--- Timp %d ---\n", step);
            print_status(printer_head, *queue_head);
        }
        
        // Conditie de oprire: coada goala si toate imprimantele libere
        int all_idle = 1;
        for (Printer *p = printer_head; p != NULL; p = p->next) {
            if (p->current_doc != NULL) {
                all_idle = 0;
                break;
            }
        }
        if (all_idle && *queue_head == NULL) {
            printf("\nToate documentele au fost tiparite. Simulare incheiata.\n");
            break;
        }
    }
}

// Functia main 
int main() {
    // Initializare sistem cu 3 imprimante
    Printer *printers = NULL;
    int printer_times[] = {2, 3, 1}; // imprimanta 2 (index 2) este cea mai rapida
    init_printers(&printers, 3, printer_times);
    
    // Coada de documente (initial goala)
    Document *queue = NULL;
    
    // Adaugam documente in coada (cu denumirile modificate)
    add_document(&queue, 101, "Articol_eng", 8);
    add_document(&queue, 102, "Factura_123", 3);
    add_document(&queue, 103, "Prezentare_ppt", 12);
    add_document(&queue, 104, "Text_postari", 5);
    
    printf("=== Sistem de gestionare a cozii de tiparire ===\n");
    printf("Imprimante disponibile: 0(timp=2), 1(timp=3), 2(timp=1)\n");
    printf("Documente adaugate: Articol_eng(8 randuri), Factura_123(3), Prezentare_ppt(12), Text_postari(5)\n\n");
    
    // Simulam procesul de tiparire (max 50 unitati de timp)
    run_simulation(printers, &queue, 50);
    
    // Testare functii bonus
    printf("\n=== Testare functii bonus ===\n");
    // Adaugam o imprimanta noua
    add_printer(&printers, 3, 2);
    print_status(printers, queue);
    
    // Vom adauga un document nou pentru test
    add_document(&queue, 105, "Test_cancel", 4);
    printf("\nInainte de anulare:\n");
    print_status(printers, queue);
    cancel_document(printers, &queue, 105);
    print_status(printers, queue);
    
    // Eliminam o imprimanta (de exemplu, imprimanta 1)
    remove_printer(&printers, 1);
    print_status(printers, queue);
    
    // Eliberare memorie
    free_all(printers, queue);
    
    return 0;
}