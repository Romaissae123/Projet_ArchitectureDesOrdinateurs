**INTRODUCTION**
---------------

-->Mini-RISC est un émulateur logiciel qui reproduit le comportement d’un processeur RISC-V 32 bits.
Il exécute les programmes binaires bruts instruction par instruction, en simulant un vrai processeur connecté à la mémoire et à de simples périphériques d’E/S.
-->Le projet met l’accent sur la clarté, la correction et la valeur pédagogique, plutôt que sur la performance.

**PHILOSOPHIE DE CONCEPTION**
--------------------------

-->L’émulateur a été conçu pour refléter le fonctionnement interne d’un vrai processeur.
-->Chaque instruction passe par les mêmes étapes que dans le matériel réel :

+++Fetch (lecture de l’instruction)

+++Décodage

+++Exécution

+++Mise à jour de l’état du processeur

-->L’implémentation privilégie la lisibilité et la justesse, pour rendre le comportement du CPU facile à étudier et à étendre.

**FONCTIONNALITÉS PRINCIPALES**
------------------------------

+++Émulation d’un cœur RISC-V 32 bits

+++Exécution de code machine binaire brut

+++Support des instructions entière, contrôle de flux et mémoire

+++Registres au style matériel avec 32 registres

+++Compteur de programme (PC) et registre d’instruction dédiés

+++Opérations de multiplication et division implémentées en logiciel

**MODÈLE MÉMOIRE ET E/S**
-----------------------

-->L’émulateur fournit un bloc contigu de mémoire mappé à une adresse de base fixe.
-->Une petite région de mémoire mappée pour l’E/S permet aux programmes d’interagir avec le système hôte.

**Mémoire :**

+++Taille : 32 mégaoctets

+++Adresse par octet, little-endian

**Périphérique E/S :**

+++Sortie de caractères

+++Sortie d’entiers signés et en hexadécimal

+++Lecture d’un caractère depuis l’entrée standard

-->Tous les accès sont vérifiés pour la validité et l’alignement, afin d’éviter un comportement indéfini.

**GESTION DES ERREURS**
-------------------------

-->L’émulateur détecte activement les comportements incorrects des programmes.
-->L’exécution s’arrête lorsqu’une instruction illégale, une adresse mémoire invalide ou un accès mal aligné est rencontré.
-->Cela facilite et sécurise le débogage des programmes en assembleur.

**ORGANISATION DU LOGICIEL**
-----------------------------

-->Le projet est divisé en deux composants principaux :

**Moteur de l’émulateur**
-->Contient l’implémentation du CPU, le système mémoire et la boucle d’exécution.

**Programmes embarqués**
-->Programmes assembleur RISC-V autonomes, compilés en binaires bruts et exécutés par l’émulateur.

-->Cette séparation permet de créer et tester de nouveaux programmes sans modifier l’émulateur lui-même.

**COMPILATION ET UTILISATION**
------------------------------

-->**Compilation de l’émulateur :**
        ***************************
             cd emulator
              make
        ***************************       


-->**Exécution d’un programme :**

        ****************************************
         ./build/emulator <fichier_binaire>
        ****************************************

L’émulateur charge le binaire à l’adresse de départ par défaut et commence l’exécution immédiatement.

**PROGRAMMES D’EXEMPLE**
-------------------------

Le dépôt inclut des programmes de démonstration tels que :

+++Exemple de sortie texte affichant un message à la console

+++Calculateur de factorielle interactif lisant des entrées et affichant les résultats

Ces programmes illustrent l’usage des opérations arithmétiques, des branches, de l’accès mémoire et de l’E/S.

**VUE TECHNIQUE**
---------------------

+++Largeur des instructions : 32 bits

+++Adressage : little-endian

+++Compteur de programme initial : 0x80000000

+++ISA supportée : RV32IM

+++Modèle d’exécution : mono-cœur, mono-thread

**PRÉREQUIS**
----------------

Pour compiler et exécuter le projet, les outils suivants sont nécessaires :

+++Compilateur C compatible GCC

+++GNU Make

+++Assembleur RISC-V pour produire les programmes binaires

**LIMITATIONS**
--------------------

+++Pas de système d’exploitation ni d’appels système

+++Pas de chargeur ELF (uniquement binaires bruts)

+++Pas de pipeline ni d’exécution hors ordre

+++Pas de support pour les nombres à virgule flottante

**AUTEURS**
-----------------

Cet émulateur a été implémenté par :

**Balsem Dakhli**
------------------
**Romaissae Ghalem**
------------------
