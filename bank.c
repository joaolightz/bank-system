// ----- INCLUDES -----

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdbool.h>
#include <windows.h>
#include <time.h>
#include "sqlite3.h"

// ----- DEFINES -----

#define MAX_CLIENTS     10

// ----- STRUCT CLIENTES -----

struct Client {
    int id;
    char name[50];
    char surname[50]; // deactivated for now
    char pass[9];
    int accountnumber;
    double balance;
    double handmoney;
    double debt;
    bool registered;
    int locked;
    int trypass;
};

struct Client client[MAX_CLIENTS];

bool bancoaberto;
bool openfirst = true;
int idlog;

// ----- BANCO DE DADOS -----

sqlite3 *db;

void closeDB() {
    sqlite3_close(db);
}

void LoadAccount(int id) {
    sqlite3_stmt *stmt;
    if(sqlite3_prepare_v2(db, "SELECT * FROM Clients WHERE ID = ?", -1, &stmt, NULL) != SQLITE_OK) {
        printf("\nError: %s.", sqlite3_errmsg(db));
        return;
    }
    sqlite3_bind_int(stmt, 1, id);

    if(sqlite3_step(stmt) == SQLITE_ROW) {
        client[id].id = sqlite3_column_int(stmt, 0);
        client[id].accountnumber = sqlite3_column_int(stmt, 1);
        strcpy(client[id].name, (char*)sqlite3_column_text(stmt, 2));
        strcpy(client[id].pass, (char*)sqlite3_column_text(stmt, 3));
        client[id].balance = sqlite3_column_double(stmt, 4);
        client[id].handmoney = sqlite3_column_double(stmt, 5);
        client[id].debt = sqlite3_column_double(stmt, 6);
        client[id].registered = true;
    }
    sqlite3_finalize(stmt);
}

void SaveAccount(int id) {
    sqlite3_stmt *stmt;
    int realId = (int)sqlite3_last_insert_rowid(db);
    client[id].id = realId;
    sqlite3_prepare_v2(db, "UPDATE Clients SET Balance = ?, HandMoney = ?, Debt = ?, Locked = ? WHERE ID = ?", -1, &stmt, NULL);
    sqlite3_bind_double(stmt, 1, client[id].balance);
    sqlite3_bind_double(stmt, 2, client[id].handmoney);
    sqlite3_bind_double(stmt, 3, client[id].debt);
    sqlite3_bind_int(stmt, 4, client[id].locked);
    sqlite3_bind_int(stmt, 5, client[id].id);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    LoadAccount(id);
}

// ----- FUNÇÕES -----

bool MinMax(int x, int y, int z) {
    if(x >= y && x <= z) return true;
    else return false;
}

void PrintSlow(char *text, int delay) {
    for(int i = 0; text[i] != '\0'; i++) {
        printf("%c", text[i]);
        fflush(stdout);
        Sleep(delay);
    }
}

void Enter() {
    printf("\nPress ENTER for continue. ");
    int c;
    while((c = getchar()) != '\n' && c != EOF);  // limpa tudo até o \n
    getchar();
}

void CreateMemberAccount(char *name, char *pass, double balance, char *surname) {
    sqlite3_stmt *check;
    sqlite3_prepare_v2(db, "SELECT ID FROM Clients WHERE Name = ?", -1, &check, NULL);
    sqlite3_bind_text(check, 1, name, -1, SQLITE_TRANSIENT);
    if(sqlite3_step(check) == SQLITE_ROW) {
        sqlite3_finalize(check);
        return;
    }
    sqlite3_finalize(check);
    for(int i = 0; i < MAX_CLIENTS; i++) {
        if(!client[i].registered) {
            int random = rand() % (9999 - 1000 + 1) + 1000;
            strcpy(client[i].name, name);
            strcpy(client[i].pass, pass);
            strcpy(client[i].surname, surname);
            client[i].id = i;
            client[i].accountnumber = random;
            client[i].registered = true;
            client[i].balance = balance;
            client[i].handmoney = 500.0;
            client[i].debt = 0.0;
            client[i].locked = false;

            sqlite3_stmt *stmt;
            sqlite3_prepare_v2(db, "INSERT INTO Clients (AccountNumber, Name, Password, Balance, HandMoney, Debt) VALUES (?, ?, ?, ?, ?, ?)", -1, &stmt, NULL);
            sqlite3_bind_int(stmt, 1, random);
            sqlite3_bind_text(stmt, 2, name, -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, pass, -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 4, balance);
            sqlite3_bind_double(stmt, 5, client[i].handmoney);
            sqlite3_bind_double(stmt, 6, client[i].debt);
            sqlite3_step(stmt);
            sqlite3_finalize(stmt);

            SaveAccount(i);

            printf("\nYou are registered with sucess. Welcome! we are happy to have it with us. Wait some seconds...", name);
            //Sleep(3000); - Ativar novamente, desativado pra debug.
            printf("\n");
            return;
        }
    }
    printf("\nThere is no space for new client. ");
    Enter();
}

void ShowBankMembers() {
    int count = 0;
    sqlite3_stmt *stmt;
    sqlite3_prepare_v2(db, "SELECT AccountNumber, Name, Balance, Debt FROM Clients", -1, &stmt, NULL);
    printf("\n| %-15s %-20s %-20s %s\n", "Account", "Name", "Balance", "Debt");
    printf("-----------------------------------------------------------------\n");
    while(sqlite3_step(stmt) == SQLITE_ROW) {
        printf("  %-15d %-20s %-20.2lf %.2lf\n", 
        sqlite3_column_int(stmt, 0), 
        sqlite3_column_text(stmt, 1), 
        sqlite3_column_double(stmt, 2),
        sqlite3_column_double(stmt, 3));
        count++;
    }
    sqlite3_finalize(stmt);
    if(count == 0) {
        printf("\nThere no clients on our bank. ");
        Sleep(2500);
        return;
    }
    Enter();
}

void ShowAccountDetails(int id) {
    char details[200];
    sqlite3_stmt *stmt;
    sqlite3_prepare_v2(db, "SELECT * FROM Clients WHERE ID = ?", -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, id);
    if(sqlite3_step(stmt) == SQLITE_ROW) {
        if(sqlite3_column_double(stmt, 6) > 0) {
            printf("\n| %-15s %-20s %-10s %s\n", "Account", "Name", "Balance", "Debt");
            printf("-----------------------------------------------------------------\n");
            sprintf(details, "  %-15d %-20s %-10.2lf %.2lf\n", 
                sqlite3_column_int(stmt, 1),
                sqlite3_column_text(stmt, 2),
                sqlite3_column_double(stmt, 4), 
                sqlite3_column_double(stmt, 6));
            PrintSlow(details, 50);
        } else {
            printf("\n| %-15s %-20s %s\n", "Account", "Name", "Balance");
            printf("------------------------------------------------------------\n");
            sprintf(details, "  %-15d %-20s %.2lf\n",
                sqlite3_column_int(stmt, 1),
                sqlite3_column_text(stmt, 2),
                sqlite3_column_double(stmt, 4));
            PrintSlow(details, 50);
        }
    }
    Sleep(5000);
    Enter();
}

void Withdraw(int id, double value) {
    if(client[id].registered) {
        if(client[id].balance >= value) {
            client[id].balance -= value;
            client[id].handmoney += value;
            //Extract(client[id].id, "", WITHDRAW, value);
            SaveAccount(client[id].id);
        } else { 
            printf("\nYou're don't have balance sufficient for withdraw this quantity.");
        }
    } else {
        printf("\nThis ID is not registered for anyone account.");
    }
}

void Deposit(int id, double value) {
    if(client[id].registered) {
        if(client[id].handmoney >= value) {
            client[id].balance += value;
            client[id].handmoney -= value;
            //Extract(client[id].id, "", DEPOSIT, value);
            SaveAccount(client[id].id);
        } else { 
            printf("\nYou're don't have money sufficient for deposit this quantity.");
        }
    } else {
        printf("\nThis ID is not registered for anyone account.");
    }
}

void Transference(int sender, int address, double value) {
    bool found = false, found2 = false;
    sqlite3_stmt *stmt;
    sqlite3_prepare_v2(db, "SELECT Name, Balance FROM Clients WHERE AccountNumber = ?", -1, &stmt, NULL);
    sqlite3_bind_int(stmt, 1, sender);
    if(sqlite3_step(stmt) == SQLITE_ROW) {
        found = true;
        sqlite3_stmt *stmt2;
        sqlite3_prepare_v2(db, "SELECT Name, Balance FROM Clients WHERE AccountNumber = ?", -1, &stmt2, NULL);
        sqlite3_bind_int(stmt2, 1, address);
        if(sqlite3_step(stmt2) == SQLITE_ROW) {
            double balanceolds = (double)sqlite3_column_double(stmt, 1);
            double balanceolda = (double)sqlite3_column_double(stmt2, 1);

            sqlite3_stmt *stmt3;
            sqlite3_prepare_v2(db, "UPDATE Clients SET Balance = ? WHERE AccountNumber = ?", -1, &stmt3, NULL); // pra qm recebe
            sqlite3_bind_double(stmt3, 1, balanceolda + value);
            sqlite3_bind_int(stmt3, 2, address);
            sqlite3_step(stmt3);
            sqlite3_finalize(stmt3);
            
            sqlite3_stmt *stmt4;
            sqlite3_prepare_v2(db, "UPDATE Clients SET Balance = ? WHERE AccountNumber = ?", -1, &stmt4, NULL); // pra qm envia
            sqlite3_bind_double(stmt4, 1, balanceolds - value);
            sqlite3_bind_int(stmt4, 2, sender);
            sqlite3_step(stmt4);
            sqlite3_finalize(stmt4);

            //Extract(i, j, TRANSFERENCESEND, value);
            //Extract(j, i, TRANSFERENCERECEIVED, value);
            printf("\nYou transfer %.2lf for %s with successfully.", value, sqlite3_column_text(stmt2, 0));
            found2 = true;
            printf("\nReturning you to the menu");
            PrintSlow("...", 750);
            Sleep(3000);
            return;
        }  
        sqlite3_finalize(stmt2);
    }
    sqlite3_finalize(stmt);
    if(!found) {
        printf("\nThe ID of Sender is not registered for anyone account.");
    }
    if(!found2) {
        printf("\nThe ID of Address is not registered for anyone account.");
    }
}

double MontanteFinal(double inicial, int juros, int tempo) {
    double total = inicial * pow(1.0 + (juros / 100.0), tempo);
    return total;
}

double JurosFinal(double inicial, int juros, int tempo) {
    double total2, total = inicial * pow(1.0 + (juros / 100.0), tempo);
    total2 = total - inicial;
    return total2;
}

void OpenBank() {
    int option, c, valueint;
    char name[50], pass[50], surname[50], cvalue[20], yn[4];
    double value;
    bool stop, found;

    if(!bancoaberto) {
        do {
            if(!openfirst) {
                while((c = getchar()) != '\n' && c != EOF);
            }
            openfirst = false;
            printf("\n---------- Bank Login ----------\n");
            printf("1 - Login\n");
            printf("2 - Register\n");
            printf("3 - Exit / Close\n");
            printf("--------------------------------\n");
            printf("What do you want to do? ");
            scanf("%d", &option);
            if(MinMax(option, 1, 3)) {
                switch(option) {
                    case 1: {
                        getchar();
                        stop = false;
                        while(!stop) {
                            found = false;
                            printf("\nUser (type 'return' to go back): ");
                            fgets(name, sizeof(name), stdin);
                            name[strcspn(name, "\n")] = '\0';
                            if(strcmp(name, "return") == 0 || strcmp(name, "Return") == 0) {
                                stop = true;
                                break;
                            }
                            sqlite3_stmt *stmt;
                            sqlite3_prepare_v2(db, "SELECT ID FROM Clients WHERE Name = ?", -1, &stmt, NULL);
                            sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
                            int vef = sqlite3_step(stmt);
                            int id = sqlite3_column_int(stmt, 0);
                            if(vef == SQLITE_ROW) {
                                found = true;
                                printf("\nPassword: ");
                                scanf("%49s", pass);
                                getchar();
                                sqlite3_stmt *stmt2;
                                sqlite3_prepare_v2(db, "SELECT ID FROM Clients WHERE Name = ? AND Password = ?", -1, &stmt2, NULL);
                                sqlite3_bind_text(stmt2, 1, name, -1, SQLITE_TRANSIENT);
                                sqlite3_bind_text(stmt2, 2, pass, -1, SQLITE_TRANSIENT);
                                while(sqlite3_step(stmt2) == SQLITE_ROW) {
                                    printf("\nYou acess your account with successfully. Wait one second... ");
                                    LoadAccount(id);
                                    bancoaberto = true;
                                    openfirst = true;
                                    idlog = id;
                                    //Sleep(5000); Desactived for debug
                                    printf("\n");
                                    return;
                                }
                                client[id].trypass--;
                                if(client[id].trypass <= 0) {
                                    printf("\nYou type wrong password many times, for security we locked your account. ");
                                    client[id].locked = 1;
                                    SaveAccount(id);
                                    Sleep(7500);
                                    stop = true;
                                    exit(0);
                                } else {
                                    printf("Incorrect Password. You can miss %d more attemps.\n", client[id].trypass);
                                    printf("\nPassword: ");
                                    scanf("%49s", pass);
                                    getchar();
                                }
                                sqlite3_finalize(stmt2);
                            }
                            sqlite3_finalize(stmt);
                            if(!found) {
                                printf("Not exists account with this name, try again.\n");
                            }
                        }
                        break;
                    }
                    case 2: {
                        for(int i = 0; i < MAX_CLIENTS; i++) {
                            if(!client[i].registered) {
                                printf("\nWelcome to the Bank! Let's register... ");
                                Sleep(2000);
                                getchar();
                                printf("\n\nType your First Name: ");
                                fgets(name, sizeof(name), stdin);
                                name[strcspn(name, "\n")] = '\0';
                                /* printf("\nHello %s! What you wants that we call you? ", name);
                                fgets(surname, sizeof(surname), stdin);
                                surname[strcspn(surname, "\n")] = '\0'; */
                                printf("\nNow, Type your Password: ");
                                scanf("%49s", pass);
                                CreateMemberAccount(name, pass, 0, "");
                                bancoaberto = true;
                                idlog = i;
                                break;
                            }
                        }
                        return;
                    }
                    case 3: {
                        printf("\n");
                        PrintSlow("Closing bank", 100);
                        PrintSlow("...", 750);
                        Sleep(3000);
                        exit(0);
                    }
                }
            } else {
                printf("\nChoose one choice correct.");
            }
        } while (option != 3);
    } else {
        do
        {
            if(!openfirst){
                while((c = getchar()) != '\n' && c != EOF); 
            }
            printf("\n---------- Bank ----------\n");
            printf("1 - Account Details\n");
            printf("2 - Withdraw\n");
            printf("3 - Deposit\n");
            printf("4 - Transference\n");
            printf("5 - Show Bank Members\n");
            printf("6 - Create Member Account (Debug)\n");
            printf("7 - Get Credits\n");
            printf("8 - Simulate Credits\n");
            printf("9 - Logout\n");
            printf("0 - Exit / Close\n");
            printf("---------------------------");
            printf("\nWhat do you want to do? ");
            scanf("%d", &option);
            if(MinMax(option, 0, 9)) {

                switch(option) {
                    case 1: {
                        ShowAccountDetails(idlog);
                        break;
                    }
                    case 2: {
                        stop = false;
                        while(!stop) {
                            printf("\nType the value that do you want Withdraw (type 'return' to go back): ");
                            scanf("%s", cvalue);
                            if(strcmp(cvalue, "Return") == 0 || strcmp(cvalue, "return") == 0) {
                                stop = true;
                                break;
                            }
                            value = atof(cvalue);
                            Withdraw(idlog, value);
                            break;
                        }
                        break;
                    }
                    case 3: {
                        stop = false;
                        while(!stop) {
                            printf("\nType the value that do you want Deposit (type 'return' to go back): ");
                            scanf("%s", cvalue);
                            if(strcmp(cvalue, "Return") == 0 || strcmp(cvalue, "return") == 0) {
                                stop = true;
                                break;
                            }
                            value = atof(cvalue);
                            Deposit(idlog, value);
                            break;
                        }
                        break;
                    }
                    case 4: {
                        stop = false;
                        while(!stop) {
                            found = false;
                            printf("\nType the Address ID for Transference (type 'return' to go back): ");
                            scanf("%s", cvalue);
                            if(strcmp(cvalue, "Return") == 0 || strcmp(cvalue, "return") == 0) {
                                stop = true;
                                break;
                            }
                            valueint = atoi(cvalue);
                            if(client[idlog].accountnumber == valueint) {
                                printf("\n");
                                PrintSlow("You can't transfer for yourself.", 100);
                                printf("\n");
                                PrintSlow("Returning you to the menu", 100);
                                PrintSlow("...", 750);
                                Sleep(3000);
                                stop = true;
                                break;
                            }
                            sqlite3_stmt *stmt;
                            sqlite3_prepare_v2(db, "SELECT Name FROM Clients WHERE AccountNumber = ?", -1, &stmt, NULL);
                            sqlite3_bind_int(stmt, 1, valueint);
                            if(sqlite3_step(stmt) == SQLITE_ROW) {
                                printf("\nYou're do you want transfer for");
                                char yn2[3];
                                sprintf(yn2, " %s?", sqlite3_column_text(stmt, 0));
                                PrintSlow(yn2, 150);
                                printf(" [Y/N]: ");
                                scanf("%3s", yn);
                                if(strcmp(yn, "y") == 0 || strcmp(yn, "Y") == 0) {
                                    printf("\nUnderstood. Now, type the value do you want transfer (type 'return' to go back): ");
                                    memset(cvalue, 0, sizeof(cvalue));
                                    scanf("%s", cvalue);
                                    found = true;
                                    if(strcmp(cvalue, "Return") == 0 || strcmp(cvalue, "return") == 0) {
                                        stop = true;
                                        return;
                                    }
                                    value = atof(cvalue);
                                    Transference(client[idlog].accountnumber, valueint, value);
                                    break;
                                }
                                else if(strcmp(yn, "n") == 0 || strcmp(yn, "N") == 0) {
                                    printf("\nYou will canceled transference");
                                    PrintSlow("...", 750);
                                    Sleep(1250);
                                    printf("\n");
                                    return;
                                }
                            }
                            sqlite3_finalize(stmt);
                            if(!found) {
                                printf("\nYou tried transfer for one ID invalid.");
                                Sleep(1500);
                            }
                        }
                        break;
                    }
                    case 5: {
                        ShowBankMembers();
                        break;
                    }
                    case 6: {
                        getchar();
                        printf("\nType Name of Client: ");
                        fgets(name, sizeof(name), stdin);
                        name[strcspn(name, "\n")] = '\0';
                        /* printf("\nAlso type Surname of Client: ");
                        fgets(surname, sizeof(surname), stdin);
                        surname[strcspn(surname, "\n")] = '\0'; */
                        printf("\nATTENTION: Type Password of Client: ");
                        scanf("%49s", pass);
                        printf("\nNow, type Balance of Client: ");
                        scanf("%lf", &value);
                        CreateMemberAccount(name, pass, value, "");
                        break;
                    }
                    case 7: { // Get Credits
                        stop = false;
                        double qnt;
                        int years;
                        while(!stop) {
                            char yn[3];
                            printf("\nIf you haven't read our credit policies, we recommend that you do so.");
                            Sleep(1500);
                            printf("\n\nDo you agree with our Credits Policies? [Y/N]: ");
                            scanf("%3s", yn);
                            if(strcmp(yn, "n") == 0 || strcmp(yn, "N") == 0) {
                                printf("\nThis obligatory that you be aware this.");
                                Sleep(1000);
                                printf("\nWe recommended that you run a Loan Simulation to accept and understood our policies.");
                                Sleep(2500);
                                printf("\n");
                                stop = true;
                                break;
                            }
                            else if(strcmp(yn, "y") == 0 || strcmp(yn, "Y") == 0) {
                                printf("\nRight, how much you need? ");
                                scanf("%lf", &qnt);
                                printf("\nHow many Years you want pay a Loan? ");
                                scanf("%d", &years);
                                printf("\nOne moment");
                                PrintSlow("...", 500);
                                printf("\n");
                                printf("\n| %-10s %-20s %-30s %-20s %-20s", "Quantity", "Years to Pay", "Debt per Month (-2%)", "Debt per Year", "Total Pay in Final");
                                printf("\n--------------------------------------------------------------------------------------------------------");
                                printf("\n  %-10.2lf %-20d %-30.2lf %-20.2lf %.2lf\n", qnt, years, JurosFinal(qnt, 13, years) / 12, JurosFinal(qnt, 13, years), MontanteFinal(qnt, 13, years));
                                Sleep(1250);
                                printf("\n");
                                printf("You're aware with our Proposal? [Y/N]: ");
                                char yn2[3];
                                scanf("%3s", yn2);
                                if(strcmp(yn2, "y") == 0 || strcmp(yn2, "Y") == 0) {
                                    bool stop2 = false, found = false;
                                    while(!stop2) {
                                        char name[50], pass[30];
                                        printf("\nConfirm Your Name: ");
                                        scanf("%49s", name);
                                        sqlite3_stmt *stmt;
                                        sqlite3_prepare_v2(db, "SELECT ID, Password, Balance FROM Clients WHERE Name = ?", -1, &stmt, NULL);
                                        sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
                                        if(sqlite3_step(stmt) == SQLITE_ROW) {
                                            found = true;
                                            printf("\nConfirm Your Password: ");
                                            scanf("%29s", pass);
                                            if(strcmp(pass, sqlite3_column_text(stmt, 1)) != 0) {
                                                printf("\nIncorrect Password. Try Again.");
                                                Sleep(1500);
                                                break; 
                                            }
                                            double newbalance = sqlite3_column_double(stmt, 2) + qnt;
                                            sqlite3_stmt *stmt2;
                                            sqlite3_prepare_v2(db, "UPDATE Clients SET Balance = ?, Debt = ? WHERE Name = ? AND Password = ?", -1, &stmt2, NULL);
                                            sqlite3_bind_double(stmt2, 1, newbalance);
                                            sqlite3_bind_double(stmt2, 2, qnt);
                                            sqlite3_bind_text(stmt2, 3, name, -1, SQLITE_TRANSIENT);
                                            sqlite3_bind_text(stmt2, 4, pass, -1, SQLITE_TRANSIENT);
                                            sqlite3_step(stmt2);
                                            sqlite3_finalize(stmt2);
                                            printf("\nCongratulations! You have obtained a loan of %.2lf for Pay to %d Years.", qnt, years);
                                            stop2 = true;
                                            stop = true;
                                            printf("\n");
                                            Enter();
                                            break;
                                        }
                                        sqlite3_finalize(stmt);
                                        if(!found) {
                                            printf("\nNot exists account with this name, try again.\n");
                                            Sleep(1500);
                                            break;
                                        }
                                    }
                                }
                                else if(strcmp(yn2, "n") == 0 || strcmp(yn2, "N") == 0) {
                                    printf("\nYou're canceled a Loan");
                                    PrintSlow("...", 750);
                                    Sleep(2000);
                                    printf("\n");
                                    return;
                                }
                                else {
                                    printf("\nType only 'Y' or 'N'.");
                                    Sleep(1500);
                                    Enter();
                                    break;
                                }
                            }
                            else {
                                printf("\nType only 'Y' or 'N'.");
                                Sleep(1500);
                                Enter();
                            }
                        }
                        break;
                    }
                    case 8: { // Simulate Credits
                        double qnt, apply, peryear, lastly;
                        int years;
                        printf("\nHow much you need? ");
                        scanf("%lf", &qnt);
                        printf("\nHow many years do you intends to pay? ");
                        scanf("%d", &years);

                        lastly = MontanteFinal(qnt, 13.0, years);
                        peryear = JurosFinal(qnt, 13.0, years);

                        printf("\nWe can offer thirteen percent of fees per Year according to our Credit Policy.");
                        Sleep(1750);
                        printf("\n\n| %-10s %-10s %-10s %-20s %-10s", "Quantity", "Years", "Fees", "Debt per Year", "Lastly");
                        printf("\n------------------------------------------------------------------------------------------");
                        printf("\n  %-10.2lf %-10d %-10d %-20.2lf %-10.2lf\n", qnt, years, 13, peryear, lastly);
                        Sleep(2500);
                        Enter();
                        break;
                    }
                    case 9: {
                        while(1) {
                            printf("\nYou are about leave your account, type your password for confirm: ");
                            scanf("%49s", pass);
                            if(strcmp(pass, client[idlog].pass) == 0) {
                                bancoaberto = false;
                                printf("\nYou leave your bank account with successfully. Wait one second... ");
                                idlog = -1;
                                Sleep(3000);
                                return;
                            } else {
                                printf("\nIncorrect Password. Try again. ");
                                Sleep(1500);
                            }
                        }
                        break;
                    }
                    case 0: {
                        printf("\n");
                        PrintSlow("Closing bank", 150);
                        PrintSlow("...", 750);
                        PrintSlow(" Goodbye! ", 150);
                        Sleep(3500);
                        exit(0);
                    }
                }

            } else {
                printf("\nChoose one choice correct!");
                Enter();
            }
        } while (option != 0);
    }
    
}

// --------------- MAIN ---------------

int main() {

    sqlite3_open("bank.db", &db);
    atexit(closeDB);
    srand(time(NULL));

    sqlite3_exec(db, 
    "CREATE TABLE IF NOT EXISTS Clients ("
    "ID INTEGER PRIMARY KEY AUTOINCREMENT,"
    "AccountNumber INTEGER,"
    "Name TEXT,"
    "Password TEXT, "
    "Balance INTEGER,"
    "HandMoney INTEGER,"
    "Debt INTEGER, "
    "Locked INT"
    ");", NULL, NULL, NULL);

    bancoaberto = false;
    for(int i = 0; i < MAX_CLIENTS; i++) {
        client[i].registered = false;
        client[i].locked = 0;
        client[i].trypass = 3;
    }
    CreateMemberAccount("Test 1", "123", 750000.0, "");
    CreateMemberAccount("Test 2", "123", 0.0, "");

    while(1) {
       OpenBank();
    }
    return 0;
}

// ------------------------------------