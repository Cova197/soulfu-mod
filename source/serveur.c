//    SoulFu Mod - serveur dédié, étape A : le jeu tourne sans fenêtre.
//    Licence GPL v3, comme le reste du jeu (license.txt).
//
// <ZZ> Ce fichier n'est compilé que dans soulfu-serveur (option -DSERVEUR) :
//      le jeu normal (soulfu, soulfu.exe) n'en contient pas une ligne.
//      serveur_args()          - Lit --salle, --duree et --rapport
//      serveur_hints()         - Pilotes SDL « dummy » : ni fenêtre visible, ni son, ni OpenGL
//      serveur_pas_debut/fin() - Mesure le temps de calcul de chaque pas du jeu
//      serveur_boucle()        - Attend le prochain pas, écrit le rapport, arrête le serveur
//      gl*()                   - OpenGL vide : le serveur ne dessine rien (54 fonctions, Windows compris)

#ifdef SERVEUR

#include <signal.h>
#ifdef _WIN32
    #include <psapi.h>
#else
    #include <sys/resource.h>
#endif

static int serveur_salle = 0;               // Salle de la carte à charger (0 = la ville)
static unsigned int serveur_duree = 0;      // Secondes avant de s'arrêter seul (0 = jamais)
static unsigned int serveur_rapport = 10;   // Secondes entre deux rapports
static volatile sig_atomic_t serveur_stop = 0;
static Uint64 serveur_pas_t0, serveur_pas_total = 0;
static unsigned int serveur_pas_nombre = 0, serveur_pas_depuis = 0;
static unsigned int serveur_debut_ms = 0, serveur_rapport_ms = 0;
static double serveur_pas_max_ms = 0.0;

static void serveur_signal(int s) { (void) s; serveur_stop = 1; }

//-----------------------------------------------------------------------------------------------
void serveur_args(int argc, char* argv[])
{
    // <ZZ> Lit les options de la ligne de commande...
    int i;
    for(i = 1; i < argc; i++)
    {
        if(strcmp(argv[i], "--salle") == 0 && i+1 < argc) serveur_salle = atoi(argv[++i]);
        else if(strcmp(argv[i], "--duree") == 0 && i+1 < argc) serveur_duree = (unsigned int) atoi(argv[++i]);
        else if(strcmp(argv[i], "--rapport") == 0 && i+1 < argc) serveur_rapport = (unsigned int) atoi(argv[++i]);
        else if(strcmp(argv[i], "--aide") == 0 || strcmp(argv[i], "--help") == 0)
        {
            printf("soulfu-serveur [--motdepasse mot] [--port n] [--salle n] [--duree secondes] [--rapport secondes]\n");
            printf("  --motdepasse  ouvre le réseau : les joueurs doivent donner ce mot de passe pour entrer\n");
            printf("  --port n      port UDP du réseau (17859 par défaut)\n");
            printf("  --salle n     salle de la carte à charger (0 = la ville)\n");
            printf("  --duree s     s'arrête seul au bout de s secondes (0 = jamais, Ctrl+C pour arrêter)\n");
            printf("  --rapport s   écrit un rapport toutes les s secondes (10 par défaut)\n");
            exit(0);
        }
    }
    if(serveur_rapport == 0) serveur_rapport = 10;
    signal(SIGINT, serveur_signal);
    signal(SIGTERM, serveur_signal);
}

//-----------------------------------------------------------------------------------------------
void serveur_hints(void)
{
    // <ZZ> Avant SDL_Init : aucun écran, aucune carte son, aucune manette ne sont nécessaires...
    SDL_SetHint(SDL_HINT_VIDEODRIVER, "dummy");
    SDL_SetHint(SDL_HINT_AUDIODRIVER, "dummy");
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_AUDIODRIVER", "dummy", 1);
}

//-----------------------------------------------------------------------------------------------
int serveur_salle_demandee(void) { return serveur_salle; }

//-----------------------------------------------------------------------------------------------
void serveur_pas_debut(void) { serveur_pas_t0 = SDL_GetPerformanceCounter(); }

void serveur_pas_fin(void)
{
    Uint64 d = SDL_GetPerformanceCounter() - serveur_pas_t0;
    double ms = (double) d * 1000.0 / (double) SDL_GetPerformanceFrequency();
    serveur_pas_total += d;
    serveur_pas_nombre++;
    serveur_pas_depuis++;
    if(ms > serveur_pas_max_ms) serveur_pas_max_ms = ms;
}

//-----------------------------------------------------------------------------------------------
static void serveur_memoire_processeur(unsigned int* memoire_ko, double* processeur_s)
{
    // <ZZ> Mémoire réellement utilisée et temps de processeur depuis le lancement...
    *memoire_ko = 0;
    *processeur_s = 0.0;
#ifdef _WIN32
    {
        PROCESS_MEMORY_COUNTERS pmc;
        FILETIME a, b, k, u;
        if(GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) *memoire_ko = (unsigned int) (pmc.WorkingSetSize / 1024);
        if(GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u))
        {
            ULARGE_INTEGER kk, uu;
            kk.LowPart = k.dwLowDateTime;  kk.HighPart = k.dwHighDateTime;
            uu.LowPart = u.dwLowDateTime;  uu.HighPart = u.dwHighDateTime;
            *processeur_s = (double) (kk.QuadPart + uu.QuadPart) / 1.0e7;
        }
    }
#else
    {
        struct rusage r;
        FILE* f = fopen("/proc/self/status", "r");
        char ligne[256];
        if(f)
        {
            while(fgets(ligne, sizeof(ligne), f))
            {
                if(strncmp(ligne, "VmRSS:", 6) == 0) { *memoire_ko = (unsigned int) atoi(ligne+6); break; }
            }
            fclose(f);
        }
        if(getrusage(RUSAGE_SELF, &r) == 0)
        {
            *processeur_s = r.ru_utime.tv_sec + r.ru_stime.tv_sec + (r.ru_utime.tv_usec + r.ru_stime.tv_usec) / 1.0e6;
        }
    }
#endif
}

//-----------------------------------------------------------------------------------------------
static void serveur_ecrire_rapport(unsigned int maintenant)
{
    unsigned int memoire, i, persos = 0, particules = 0, monstres = 0, bougent = 0;
    static float avant_xy[MAX_CHARACTER][2];
    static unsigned char avant_on[MAX_CHARACTER];
    double processeur, secondes, moyenne;
    static double processeur_avant = 0.0;
    static unsigned int ms_avant = 0;
    serveur_memoire_processeur(&memoire, &processeur);
    repeat(i, MAX_CHARACTER)
    {
        float* xy = (float*) main_character_data[i];
        if(main_character_on[i])
        {
            persos++;
            if(main_character_data[i][78] == TEAM_MONSTER) monstres++;
            if(avant_on[i] && (xy[0] != avant_xy[i][0] || xy[1] != avant_xy[i][1])) bougent++;
            avant_xy[i][0] = xy[0];  avant_xy[i][1] = xy[1];
        }
        avant_on[i] = main_character_on[i];
    }
    repeat(i, MAX_PARTICLE) if(main_particle_on[i]) particules++;
    secondes = (maintenant - serveur_rapport_ms) / 1000.0;
    if(secondes <= 0.0) secondes = 1.0;
    moyenne = serveur_pas_nombre ? ((double) serveur_pas_total * 1000.0 / (double) SDL_GetPerformanceFrequency()) / serveur_pas_nombre : 0.0;
    printf("SERVEUR %u s : %.1f pas/s, calcul %.3f ms par pas (max %.3f), processeur %.1f %%, memoire %u Ko, salle %d, %u persos dont %u monstres, %u ont bouge, %u particules\n",
        (maintenant - serveur_debut_ms) / 1000, serveur_pas_depuis / secondes, moyenne, serveur_pas_max_ms,
        (ms_avant && maintenant > ms_avant) ? (processeur - processeur_avant) * 100000.0 / (double) (maintenant - ms_avant) : 0.0,
        memoire, (int) map_current_room, persos, monstres, bougent, particules);
    serveur_reseau_rapport(maintenant - serveur_rapport_ms);
    fflush(stdout);
    log_message("INFO:   Serveur : %.1f pas/s, %.3f ms par pas, %u Ko, %u persos", serveur_pas_depuis / secondes, moyenne, memoire, persos);
    processeur_avant = processeur;
    ms_avant = maintenant;
    serveur_pas_depuis = 0;
    serveur_pas_max_ms = 0.0;
    serveur_rapport_ms = maintenant;
}

//-----------------------------------------------------------------------------------------------
void serveur_boucle(void)
{
    // <ZZ> Appelé une fois par tour de la boucle principale...
    unsigned int maintenant = SDL_GetTicks();
    if(serveur_debut_ms == 0) { serveur_debut_ms = maintenant;  serveur_rapport_ms = maintenant; }
    if(maintenant - serveur_rapport_ms >= serveur_rapport * 1000) serveur_ecrire_rapport(maintenant);
    if(serveur_stop || (serveur_duree && maintenant - serveur_debut_ms >= serveur_duree * 1000))
    {
        if(maintenant - serveur_rapport_ms >= 500) serveur_ecrire_rapport(maintenant);
        printf("SERVEUR arret : %u pas en %u s\n", serveur_pas_nombre, (maintenant - serveur_debut_ms) / 1000);
        fflush(stdout);
        quitgame = TRUE;
    }
    // Pas d'image à dessiner : on rend la main au système jusqu'au prochain pas (16 ms)...
    if(main_timer_length < 16) SDL_Delay(1);
}

//-----------------------------------------------------------------------------------------------
// OpenGL vide.  Le serveur ne dessine rien, mais le moteur appelle ces fonctions en chargeant
// les textures et en préparant les fenêtres...  Les matrices lues valent l'identité.
#define GLVIDE(nom, args) void APIENTRY nom args { }
GLVIDE(glAlphaFunc, (GLenum a, GLclampf b))
GLVIDE(glBegin, (GLenum a))
GLVIDE(glBindTexture, (GLenum a, GLuint b))
GLVIDE(glBlendFunc, (GLenum a, GLenum b))
GLVIDE(glClear, (GLbitfield a))
GLVIDE(glClearColor, (GLclampf a, GLclampf b, GLclampf c, GLclampf d))
GLVIDE(glClearStencil, (GLint a))
GLVIDE(glColor3ubv, (const GLubyte* a))
GLVIDE(glColor4f, (GLfloat a, GLfloat b, GLfloat c, GLfloat d))
GLVIDE(glColor4ubv, (const GLubyte* a))
GLVIDE(glColorMask, (GLboolean a, GLboolean b, GLboolean c, GLboolean d))
GLVIDE(glDeleteTextures, (GLsizei a, const GLuint* b))
GLVIDE(glDepthFunc, (GLenum a))
GLVIDE(glDepthMask, (GLboolean a))
GLVIDE(glDepthRange, (GLclampd a, GLclampd b))
GLVIDE(glDisable, (GLenum a))
GLVIDE(glEnable, (GLenum a))
GLVIDE(glEnd, (void))
GLVIDE(glFeedbackBuffer, (GLsizei a, GLenum b, GLfloat* c))
GLVIDE(glFrontFace, (GLenum a))
GLVIDE(glFrustum, (GLdouble a, GLdouble b, GLdouble c, GLdouble d, GLdouble e, GLdouble f))
GLVIDE(glLoadIdentity, (void))
GLVIDE(glLoadMatrixf, (const GLfloat* a))
GLVIDE(glMatrixMode, (GLenum a))
GLVIDE(glMultMatrixf, (const GLfloat* a))
GLVIDE(glOrtho, (GLdouble a, GLdouble b, GLdouble c, GLdouble d, GLdouble e, GLdouble f))
GLVIDE(glPopAttrib, (void))
GLVIDE(glPopMatrix, (void))
GLVIDE(glPushAttrib, (GLbitfield a))
GLVIDE(glPushMatrix, (void))
GLVIDE(glRotatef, (GLfloat a, GLfloat b, GLfloat c, GLfloat d))
GLVIDE(glScalef, (GLfloat a, GLfloat b, GLfloat c))
GLVIDE(glScissor, (GLint a, GLint b, GLsizei c, GLsizei d))
GLVIDE(glShadeModel, (GLenum a))
GLVIDE(glStencilFunc, (GLenum a, GLint b, GLuint c))
GLVIDE(glStencilMask, (GLuint a))
GLVIDE(glStencilOp, (GLenum a, GLenum b, GLenum c))
GLVIDE(glTexCoord2f, (GLfloat a, GLfloat b))
GLVIDE(glTexCoord2fv, (const GLfloat* a))
GLVIDE(glTexEnvi, (GLenum a, GLenum b, GLint c))
GLVIDE(glTexImage2D, (GLenum a, GLint b, GLint c, GLsizei d, GLsizei e, GLint f, GLenum g, GLenum h, const GLvoid* i))
GLVIDE(glTexParameterf, (GLenum a, GLenum b, GLfloat c))
GLVIDE(glTexParameteri, (GLenum a, GLenum b, GLint c))
GLVIDE(glTranslatef, (GLfloat a, GLfloat b, GLfloat c))
GLVIDE(glVertex2f, (GLfloat a, GLfloat b))
GLVIDE(glVertex2fv, (const GLfloat* a))
GLVIDE(glVertex3f, (GLfloat a, GLfloat b, GLfloat c))
GLVIDE(glVertex3fv, (const GLfloat* a))
GLVIDE(glViewport, (GLint a, GLint b, GLsizei c, GLsizei d))
void APIENTRY glGenTextures(GLsizei n, GLuint* t)
{
    static GLuint suivant = 1;
    GLsizei i;
    for(i = 0; i < n; i++) t[i] = suivant++;
}
void APIENTRY glGetFloatv(GLenum a, GLfloat* v)
{
    int i;
    (void) a;
    for(i = 0; i < 16; i++) v[i] = (i % 5 == 0) ? 1.0f : 0.0f;
}
void APIENTRY glGetIntegerv(GLenum a, GLint* v)
{
    *v = (a == GL_MAX_TEXTURE_SIZE) ? 4096 : 0;
}
GLint APIENTRY glRenderMode(GLenum a)
{
    (void) a;
    return 0;
}
const GLubyte* APIENTRY glGetString(GLenum a)
{
    (void) a;
    return (const GLubyte*) "soulfu-serveur (sans OpenGL)";
}

#endif
