Bonjour/Bonsoir Jean-Philip,

Voici notre volet 2 en INF707. 

Prérequis :
- Installer extension CMake pour Visual Studio
- Installer Vulkan SDK (https://vulkan.lunarg.com/sdk/home)

Compiler le code source avec le CMakeList fourni;
Exécuter CourseAuxCourses.exe;

Utiliser les flèches pour contrôler le véhicule (représenter par l'un des bonhommes de neige, l'autre est un obstacle soumis à la gravité);
Utiliser Esc/Échap pour libérer la souris;
Utiliser la barre espace pour mettre le jeu en pause;
Utiliser P pour respawn au dernier checkpoint de manière lancée (en gardant la position, la rotation, la vitesse linéaire et la vitesse angulaire auxquelles vous avez touché le dernier checkpoint);
Utiliser O pour respawn au dernier checkpoint de manière statique (en gardant seulement la position et la rotation auxquelles vous avez touché le dernier checkpoint);
Les respawns sont réalisables dès l'apparition;
Cliquer la fenêtre pour capturer la souris;
Utiliser Alt+F4 pour fermer le programme;

Il y a 5 checkpoints à franchir. À chaque passage, il y a un mesasge en console. Lorsqu'ils sont tous franchis, il y a un dernier message en console et la simulation s'arrête sur un écran de fin.

Une fois le jeu en pause ou la partie finie, utiliser R pour recommencer la partie et Q pour arrêter le programme.

P.S. : On sait que c'est galère de se déplacer, on a pas encore trop regarder on a juste créé un véhicule avec la classe Jolt fournie. On regardera plus tard comment on souhaite le rendre plus ou moins maniable.

À demain !