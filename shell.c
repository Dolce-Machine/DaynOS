#include "shell.h"
#include "terminal.h"
#include "kstring.h"
#include "io.h"
#include "timer.h"
#include "animation.h"

#define INPUT_MAX 128

static char input[INPUT_MAX + 1]; // +1 pour le '\0' final
static int input_len = 0;

static void prompt(void)
{
    terminal_setcolor(vga_couleur(VGA_CYAN_CLAIR, VGA_NOIR));
    terminal_write("Dayn.OS # ");
    terminal_setcolor(vga_couleur(VGA_BLANC, VGA_NOIR));
    input_len = 0;
}

/* ---------- Commandes ---------- */

static void cmd_help(const char *args);
static void cmd_clear(const char *args);
static void cmd_echo(const char *args);
static void cmd_about(const char *args);
static void cmd_reboot(const char *args);
static void cmd_uptime(const char *args);
static void cmd_logo(const char *args);
static void cmd_dayn(const char *args);

typedef struct
{
    const char *nom;
    const char *description; // 0 = commande secrète, absente de help
    void (*executer)(const char *args);
} shell_command_t;

// Table des commandes : en ajouter une = une ligne ici + sa fonction
static const shell_command_t commandes[] = {
    {"help", "liste les commandes connues", cmd_help},
    {"clear", "efface l'écran", cmd_clear},
    {"echo", "répète ce qu'on lui murmure", cmd_echo},
    {"about", "qui est Dayn.OS ?", cmd_about},
    {"logo", "fait réapparaître le visage de Dayn.OS", cmd_logo},
    {"uptime", "depuis combien de temps Dayn.OS veille", cmd_uptime},
    {"reboot", "retour au néant, puis renaissance", cmd_reboot},
    {"dayn", 0, cmd_dayn},
};

#define NB_COMMANDES (sizeof(commandes) / sizeof(commandes[0]))

static void cmd_help(const char *args)
{
    (void)args;
    for (unsigned i = 0; i < NB_COMMANDES; i++)
    {
        if (commandes[i].description == 0)
            continue; // une commande secrète le reste
        terminal_setcolor(vga_couleur(VGA_JAUNE, VGA_NOIR));
        terminal_write("  ");
        terminal_write(commandes[i].nom);
        // Alignement en colonne : les noms font au plus 8 caractères
        for (size_t n = k_strlen(commandes[i].nom); n < 10; n++)
            terminal_putchar(' ');
        terminal_setcolor(vga_couleur(VGA_GRIS_CLAIR, VGA_NOIR));
        terminal_printf("%s\n", commandes[i].description);
    }
}

static void cmd_clear(const char *args)
{
    (void)args;
    terminal_clear();
}

static void cmd_echo(const char *args)
{
    terminal_printf("%s\n", args);
}

static void cmd_about(const char *args)
{
    (void)args;
    terminal_setcolor(vga_couleur(VGA_CYAN_CLAIR, VGA_NOIR));
    terminal_write("Dayn.OS");
    terminal_setcolor(vga_couleur(VGA_GRIS_CLAIR, VGA_NOIR));
    terminal_write(" - noyau x86 32 bits, NASM + C99, amorcé par GRUB (Multiboot 1)\n");

    // L'indice qui mène à la commande secrète "dayn"
    timer_sleep(1500);
    terminal_setcolor(vga_couleur(VGA_GRIS_FONCE, VGA_NOIR));
    animation_taper("...on raconte qu'il répond quand on l'appelle par son nom.\n", 50);
}

static void cmd_dayn(const char *args)
{
    (void)args;
    animation_message_cache();
}

// Affiche un nombre sur 2 chiffres (le printf maison ne gère pas %02u)
static void print_2digits(uint32_t n)
{
    if (n < 10)
        terminal_putchar('0');
    terminal_printf("%u", n);
}

static void cmd_uptime(const char *args)
{
    (void)args;
    uint32_t t = timer_ticks();
    uint32_t secondes = t / TIMER_HZ;

    terminal_write("Dayn.OS veille depuis ");
    print_2digits(secondes / 3600);
    terminal_putchar(':');
    print_2digits((secondes / 60) % 60);
    terminal_putchar(':');
    print_2digits(secondes % 60);
    terminal_printf("  (%u ticks)\n", t);
}

static void cmd_logo(const char *args)
{
    (void)args;
    animation_logo();
}

static void cmd_reboot(const char *args)
{
    (void)args;
    terminal_write("Retour au néant...\n");
    // Le contrôleur clavier 8042 peut tirer la ligne RESET du CPU (commande 0xFE)
    while (inb(0x64) & 0x02)
    {
    }
    outb(0x64, 0xFE);
    // Si le matériel ignore la commande, on s'arrête proprement
    for (;;)
        __asm__ volatile("cli; hlt");
}

/* ---------- Interpréteur ---------- */

static void execute(char *ligne)
{
    // Ignore les espaces en tête
    while (*ligne == ' ')
        ligne++;
    if (*ligne == '\0')
        return;

    // Coupe la ligne en "nom" + "arguments" au premier espace
    char *args = ligne;
    while (*args != '\0' && *args != ' ')
        args++;
    if (*args == ' ')
    {
        *args++ = '\0';
        while (*args == ' ')
            args++;
    }

    for (unsigned i = 0; i < NB_COMMANDES; i++)
    {
        if (k_strcmp(ligne, commandes[i].nom) == 0)
        {
            commandes[i].executer(args);
            return;
        }
    }

    terminal_setcolor(vga_couleur(VGA_ROUGE_CLAIR, VGA_NOIR));
    terminal_printf("\"%s\" ? Ce mot ne signifie rien ici. (tapez 'help')\n", ligne);
}

void shell_init(void)
{
    prompt();
}

void shell_input(char c)
{
    if (c == '\b')
    {
        // On n'efface que ce qui a été tapé, jamais le prompt
        if (input_len > 0)
        {
            input_len--;
            terminal_putchar('\b');
        }
    }
    else if (c == '\n')
    {
        terminal_putchar('\n');
        input[input_len] = '\0';
        execute(input);
        prompt();
    }
    else if (c >= ' ' && input_len < INPUT_MAX)
    {
        // Caractères imprimables uniquement (Échap et Tab sont ignorés)
        input[input_len++] = c;
        terminal_putchar(c);
    }
}
