/* Napisati program koji �ita datoteku racuni.txt u kojoj su
zapisani nazivi svih datoteka koji predstavljaju pojedini ra�un.

Na po�etku svake datoteke je zapisan datum u kojem vremenu je ra�un izdat
u formatu YYYY-MM-DD. Svaki sljede�i red u datoteci predstavlja artikl u
formatu naziv, koli�ina, cijena.

Potrebno je formirati vezanu listu ra�una sortiranu po datumu. Svaki �vor
vezane liste sadr�ava vezanu listu artikala sortiranu po nazivu artikla.
Nakon toga potrebno je omogu�iti upit kojim �e korisnik saznati koliko je
novaca sveukupno potro�eno na specifi�ni artikl u odre�enom vremenskom
razdoblju i u kojoj je koli�ini isti kupljen. */


#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 1024

#define EXIT_SUCCESS 0
#define FILE_OPEN_ERROR -1
#define MALLOC_ERROR -2
#define SCANF_ERROR -3

struct article;
typedef struct article* ArticlePosition;
typedef struct article {
    char name[20];
    int quantity;
    int price;
    ArticlePosition next;
} Article;

struct receipt;
typedef struct receipt* ReceiptPosition;
typedef struct receipt {
    char date[11];
    Article headArticle;
    ReceiptPosition next;
} Receipt;

int addArticle(ArticlePosition head, ArticlePosition article);
int addReceipt(ReceiptPosition head, ReceiptPosition receipt);
int readReceipt(char* fileName, ReceiptPosition headReceipt);
int printArticles(ArticlePosition article);
int printReceipts(ReceiptPosition receipt);
int getArticleInPeriod(ReceiptPosition currentReceipt, char* article, char* startDate, char* endDate, int* income, int* count);
int deleteArticles(ArticlePosition articleHead);
int deleteReceipts(ReceiptPosition receiptHead);

int main()
{
    int income = 0, count = 0;
    char article[100] = { 0 };
    char startDate[20] = { 0 }, endDate[20] = { 0 };
    char currReceipt[MAX_LINE] = { 0 };

    FILE* filePointer = NULL;

    Receipt headReceipt = {
        .date = {0},
        .headArticle = { .next = NULL },
        .next = NULL
    };

    filePointer = fopen("racuni.txt", "r");

    if (filePointer == NULL) {
        printf("File could not be opened.\n");
        return FILE_OPEN_ERROR;
    }

    while (fgets(currReceipt, MAX_LINE, filePointer) != NULL) {
        currReceipt[strcspn(currReceipt, "\n")] = 0;

        printf("%s\n", currReceipt);

        if (readReceipt(currReceipt, &headReceipt) != EXIT_SUCCESS) {
            fclose(filePointer);
            deleteReceipts(&headReceipt);
            return FILE_OPEN_ERROR;
        }
    }

    fclose(filePointer);

    printReceipts(headReceipt.next);

    printf("\nEnter article name: ");

    if (scanf("%99s", article) != 1)
        return SCANF_ERROR;

    printf("Enter start date (YYYY-MM-DD): ");

    if (scanf("%19s", startDate) != 1)
        return SCANF_ERROR;

    printf("Enter end date (YYYY-MM-DD): ");

    if (scanf("%19s", endDate) != 1)
        return SCANF_ERROR;

    getArticleInPeriod(
        headReceipt.next,
        article,
        startDate,
        endDate,
        &income,
        &count
    );

    printf("Income of %d %s articles: %d\n", count, article, income);

    deleteReceipts(&headReceipt);

    return EXIT_SUCCESS;
}

int addArticle(ArticlePosition head, ArticlePosition article)
{
    ArticlePosition current = head;

    while (current->next != NULL &&
        strcmp(current->next->name, article->name) < 0)
    {
        current = current->next;
    }

    article->next = current->next;
    current->next = article;

    return EXIT_SUCCESS;
}

int addReceipt(ReceiptPosition head, ReceiptPosition receipt)
{
    ReceiptPosition current = head;

    while (current->next != NULL &&
        strcmp(current->next->date, receipt->date) <= 0)
    {
        current = current->next;
    }

    receipt->next = current->next;
    current->next = receipt;

    return EXIT_SUCCESS;
}

int readReceipt(char* fileName, ReceiptPosition headReceipt)
{
    char dateString[20] = { 0 };
    char name[20] = { 0 };

    int quantity = 0;
    int price = 0;

    FILE* filePointer = NULL;

    ReceiptPosition newReceipt = NULL;
    ArticlePosition newArticle = NULL;

    filePointer = fopen(fileName, "r");

    if (filePointer == NULL) {
        printf("File could not be opened.\n");
        return FILE_OPEN_ERROR;
    }

    newReceipt = (ReceiptPosition)malloc(sizeof(Receipt));

    if (newReceipt == NULL) {
        fclose(filePointer);
        printf("Malloc error.\n");
        return MALLOC_ERROR;
    }

    if (fgets(dateString, sizeof(dateString), filePointer) == NULL) {
        fclose(filePointer);
        free(newReceipt);
        return SCANF_ERROR;
    }

    dateString[strcspn(dateString, "\n")] = 0;

    strcpy(newReceipt->date, dateString);

    newReceipt->headArticle.next = NULL;
    newReceipt->next = NULL;

    while (fscanf(filePointer, " %19[^,], %d, %d",
        name, &quantity, &price) == 3)
    {
        newArticle = (ArticlePosition)malloc(sizeof(Article));

        if (newArticle == NULL) {
            printf("Malloc error.\n");

            deleteArticles(&newReceipt->headArticle);
            free(newReceipt);
            fclose(filePointer);

            return MALLOC_ERROR;
        }

        strcpy(newArticle->name, name);
        newArticle->quantity = quantity;
        newArticle->price = price;
        newArticle->next = NULL;

        addArticle(&newReceipt->headArticle, newArticle);
    }

    addReceipt(headReceipt, newReceipt);

    fclose(filePointer);

    return EXIT_SUCCESS;
}

int printArticles(ArticlePosition current)
{
    while (current != NULL) {
        printf("\t%s, %d, %d\n",
            current->name,
            current->quantity,
            current->price);

        current = current->next;
    }

    return EXIT_SUCCESS;
}

int printReceipts(ReceiptPosition current)
{
    while (current != NULL) {
        printf("Receipt from date %s:\n", current->date);

        printArticles(current->headArticle.next);

        current = current->next;
    }

    return EXIT_SUCCESS;
}

int getArticleInPeriod(
    ReceiptPosition currentReceipt,
    char* article,
    char* startDate,
    char* endDate,
    int* income,
    int* count)
{
    ArticlePosition currentArticle = NULL;

    // Move to first receipt with date equal to or greater than startDate
    while (currentReceipt != NULL &&
        strcmp(currentReceipt->date, startDate) < 0)
    {
        currentReceipt = currentReceipt->next;
    }

    while (currentReceipt != NULL &&
        strcmp(currentReceipt->date, endDate) <= 0)
    {
        currentArticle = currentReceipt->headArticle.next;

        while (currentArticle != NULL) {
            if (strcmp(currentArticle->name, article) == 0) {
                *income += currentArticle->quantity * currentArticle->price;

                *count += currentArticle->quantity;
            }

            currentArticle = currentArticle->next;
        }

        currentReceipt = currentReceipt->next;
    }

    return EXIT_SUCCESS;
}

int deleteArticles(ArticlePosition articleHead)
{
    ArticlePosition temp = NULL;

    while (articleHead->next != NULL) {
        temp = articleHead->next;
        articleHead->next = temp->next;

        free(temp);
    }

    return EXIT_SUCCESS;
}

int deleteReceipts(ReceiptPosition receiptHead)
{
    ReceiptPosition temp = NULL;

    while (receiptHead->next != NULL) {
        temp = receiptHead->next;
        receiptHead->next = temp->next;

        deleteArticles(&temp->headArticle);

        free(temp);
    }

    return EXIT_SUCCESS;
}
