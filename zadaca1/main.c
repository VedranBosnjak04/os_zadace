#define _XOPEN_SOURCE 700

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>

/*
    Globalna varijabla broj.
    Ona pamti koji se broj trenutno obrađuje.
    Koristi se i u glavnom programu i u funkcijama za signale.
*/
int broj = 0;

/*
    Imena datoteka koje program koristi.
    obrada.txt - u nju se zapisuju kvadrati brojeva.
    status.txt - u nju se zapisuje dokle je program stigao.
*/
char ime_obrada[] = "obrada.txt";
char ime_status[] = "status.txt";

/*
    Funkcija posao simulira dugotrajni posao.
    U ovom programu posao znači računanje kvadrata broja.
    Na primjer: ako je n = 5, funkcija vraća 25.
*/
long posao(int n)
{
    return (long)n * n;
}

/*
    Funkcija korijen računa korijen zadnjeg broja iz obrada.txt.

    Koristi se kada je u status.txt zapisana nula.
    Nula znači da je program prije bio naglo prekinut.

    Na primjer:
    ako je zadnji broj u obrada.txt jednak 25,
    funkcija vraća 5.
*/
int korijen(long kvadrat)
{
    int i = 1;

    while ((long)i * i < kvadrat) {
        i++;
    }

    return i;
}

/*
    Ova funkcija se poziva kada program primi signal SIGUSR1.

    SIGUSR1 ne prekida program.
    On samo ispisuje trenutni broj koji program obrađuje.
*/
void prekid_sigusr1(int sig)
{
    /*
        Ova linija služi da se izbjegne upozorenje prevoditelja,
        jer se varijabla sig ne koristi u funkciji.
    */
    (void)sig;

    printf("SIGUSR1: trenutni broj je %d\n", broj);
}

/*
    Ova funkcija se poziva kada program primi signal SIGTERM.

    SIGTERM služi za uredan završetak programa.
    Prije završetka program u status.txt zapisuje zadnji broj.
*/
void prekid_sigterm(int sig)
{
    FILE *datoteka;

    /*
        Ova linija služi da se izbjegne upozorenje prevoditelja,
        jer se varijabla sig ne koristi u funkciji.
    */
    (void)sig;

    /*
        Otvara se status.txt za pisanje.
        Slovo "w" znači da se stari sadržaj briše
        i upisuje se novi sadržaj.
    */
    datoteka = fopen(ime_status, "w");

    /*
        Ako je datoteka uspješno otvorena,
        u nju se zapisuje zadnji obrađeni broj.
    */
    if (datoteka != NULL) {
        fprintf(datoteka, "%d\n", broj);
        fclose(datoteka);
    }

    printf("SIGTERM: zapisujem broj %d u status.txt i zavrsavam program.\n", broj);

    /*
        Program se uredno završava.
    */
    exit(0);
}

int main(void)
{
    /*
        Pokazivač na datoteku.
        Koristi se za otvaranje, čitanje i pisanje u datoteke.
    */
    FILE *datoteka;

    /*
        Varijabla x čuva rezultat obrade,
        odnosno kvadrat trenutnog broja.
    */
    long x;

    /*
        Varijabla zadnji_broj čuva zadnji broj pročitan
        iz datoteke obrada.txt.
    */
    long zadnji_broj;

    /*
        Ovdje se maskiraju signali, kao u prezentaciji.

        Kada program primi SIGUSR1,
        poziva se funkcija prekid_sigusr1.

        Kada program primi SIGTERM,
        poziva se funkcija prekid_sigterm.
    */
    sigset(SIGUSR1, prekid_sigusr1);
    sigset(SIGTERM, prekid_sigterm);

    /*
        SIGINT ne maskiramo.
        To znači da Ctrl+C odmah prekida program.

        Tada u status.txt ostaje 0,
        pa program kod sljedećeg pokretanja zna
        da je prije bio naglo prekinut.
    */

    /*
        Ispisuje se PID programa.
        PID je broj procesa i koristi se za slanje signala.
    */
    printf("Poceo program PID=%d\n", getpid());

    /*
        Otvara se status.txt za čitanje.
        Iz te datoteke program saznaje dokle je prije stigao.
    */
    datoteka = fopen(ime_status, "r");

    /*
        Ako se status.txt ne može otvoriti,
        program ispisuje grešku i završava.
    */
    if (datoteka == NULL) {
        printf("Greska: ne mogu otvoriti status.txt\n");
        return 1;
    }

    /*
        Iz status.txt čita se broj.
        Taj broj se sprema u globalnu varijablu broj.
    */
    fscanf(datoteka, "%d", &broj);

    /*
        Datoteku zatvaramo nakon čitanja.
    */
    fclose(datoteka);

    /*
        Ako je broj jednak 0, znači da je program
        prije bio naglo prekinut pomoću SIGINT, odnosno Ctrl+C.

        Tada program mora analizirati obrada.txt
        i pronaći gdje treba nastaviti.
    */
    if (broj == 0) {
        /*
            Otvara se obrada.txt za čitanje.
        */
        datoteka = fopen(ime_obrada, "r");

        /*
            Ako se obrada.txt ne može otvoriti,
            program ispisuje grešku i završava.
        */
        if (datoteka == NULL) {
            printf("Greska: ne mogu otvoriti obrada.txt\n");
            return 1;
        }

        /*
            Na početku zadnji_broj postavljamo na 0.
        */
        zadnji_broj = 0;

        /*
            Čitaju se svi brojevi iz obrada.txt
            dok se ne dođe do kraja datoteke.

            Nakon petlje, u varijabli zadnji_broj
            ostat će zadnji pročitani broj iz datoteke.
        */
        while (fscanf(datoteka, "%ld", &x) == 1) {
            zadnji_broj = x;
        }

        /*
            Zatvara se obrada.txt nakon čitanja.
        */
        fclose(datoteka);

        /*
            Iz zadnjeg kvadrata računa se korijen.

            Na primjer:
            ako je zadnji_broj = 36,
            korijen je 6,
            pa program nastavlja od broja 7.
        */
        broj = korijen(zadnji_broj);

        printf("Status je 0. Zadnji broj u obrada.txt je %ld.\n", zadnji_broj);
        printf("Nastavljam nakon broja %d.\n", broj);
    } else {
        /*
            Ako status nije 0, program normalno nastavlja
            nakon broja koji je zapisan u status.txt.
        */
        printf("Status je %d. Nastavljam nakon tog broja.\n", broj);
    }

    /*
        Prije nastavka rada u status.txt se upisuje 0.

        To označava da je program trenutno u radu.
        Ako se program sada naglo prekine,
        u status.txt će ostati 0.
    */
    datoteka = fopen(ime_status, "w");

    /*
        Ako se status.txt ne može otvoriti za pisanje,
        program ispisuje grešku i završava.
    */
    if (datoteka == NULL) {
        printf("Greska: ne mogu pisati u status.txt\n");
        return 1;
    }

    /*
        Upisuje se 0 u status.txt.
    */
    fprintf(datoteka, "0\n");

    /*
        Zatvara se status.txt.
    */
    fclose(datoteka);

    /*
        Beskonačna petlja.
        Program stalno računa nove kvadrate
        sve dok se ne prekine signalom.
    */
    while (1) {
        /*
            Broj se povećava za 1.
            Ako je prije bio 5, sada postaje 6.
        */
        broj = broj + 1;

        /*
            Poziva se funkcija obrada.
            Ona računa kvadrat trenutnog broja.
        */
        x = posao(broj);

        /*
            Otvara se obrada.txt za dodavanje.
            Slovo "a" znači append, odnosno dodavanje na kraj datoteke.
        */
        datoteka = fopen(ime_obrada, "a");

        /*
            Ako se obrada.txt ne može otvoriti za pisanje,
            program ispisuje grešku i završava.
        */
        if (datoteka == NULL) {
            printf("Greska: ne mogu pisati u obrada.txt\n");
            return 1;
        }

        /*
            Izračunati kvadrat zapisuje se u obrada.txt.
            Svaki rezultat ide u novi red.
        */
        fprintf(datoteka, "%ld\n", x);

        /*
            Datoteka se zatvara nakon pisanja.
        */
        fclose(datoteka);

        /*
            Na ekran se ispisuje koji se broj obrađuje
            i koji je njegov kvadrat.
        */
        printf("broj = %d, kvadrat = %ld\n", broj, x);

        /*
            Program čeka 5 sekundi.
            To simulira dugotrajni posao,
            kako bi se tijekom rada mogli slati signali.
        */
        sleep(5);
    }

    return 0;
}