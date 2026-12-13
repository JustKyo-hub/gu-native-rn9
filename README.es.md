# MHGU para Android y PC

Juega tu propia copia de Monster Hunter Generations Ultimate de forma nativa: en Android, con controles táctiles pensados para
teléfonos, y en PC con Windows, con teclado y mouse o con un mando. No es un emulador: el código del juego se traduce para
correr directamente en tu dispositivo. Los dos usan la misma carpeta del juego, que creas una sola vez a partir de tu copia.

**Este proyecto no incluye código del juego, archivos del juego, ROMs ni keys. Necesitas tu propia copia del juego.**

[Read this guide in English](README.md)

La versión más nueva está en [Releases](../../releases/latest): el APK para Android y `MHGU-PC-<versión>.zip` para PC.
Habla con otros jugadores y pide ayuda en el [Discord](https://discord.gg/sk5xEjEMwF) de la comunidad.

**¿En iOS?** El port para iOS lo hace Moka Illustra ([mokaillustra](https://github.com/mokaillustra)), a cargo del desarrollo oficial para iOS, en un fork de este proyecto: [mhgu-recomp-ios](https://github.com/mokaillustra/mhgu-recomp-ios). Todo lo de iOS se ve ahí.

**¿La misma partida en tu PC y en tu teléfono?** Mira [Jugar en la PC y en el teléfono con la misma partida (Google Drive)](#jugar-en-la-pc-y-en-el-teléfono-con-la-misma-partida-google-drive).

## Contenido

- [Jugar en la PC y en el teléfono con la misma partida (Google Drive)](#jugar-en-la-pc-y-en-el-teléfono-con-la-misma-partida-google-drive)
- [Android](#android): [Qué ofrece](#qué-ofrece), [¿Qué tan bien corre?](#qué-tan-bien-corre),
  [Qué necesitas](#qué-necesitas), [Instalación](#instalación), [Partidas](#partidas), [Trucos y mods](#trucos-y-mods),
  [Multijugador](#multijugador), [Dónde se guarda cada cosa](#dónde-se-guarda-cada-cosa),
  [Actualizar](#actualizar-a-una-versión-nueva), [Pasarte a la app oficial](#pasarte-a-la-app-oficial),
  [Desinstalar](#desinstalar), [Samsung: Game Booster](#samsung-game-booster), [Si algo falla](#si-algo-falla)
- [PC (Windows)](#pc-windows): [Qué ofrece](#qué-ofrece-1), [¿Qué tan bien corre?](#qué-tan-bien-corre-1),
  [Qué necesitas](#qué-necesitas-1), [Instalación](#instalación-1), [Controles](#controles), [Gráficos y FPS](#gráficos-y-fps),
  [Partidas](#partidas-1), [Trucos y mods](#trucos-y-mods-1), [Multijugador](#multijugador-1),
  [Dónde se guarda cada cosa](#dónde-se-guarda-cada-cosa-1), [Actualizar](#actualizar-a-una-versión-nueva-1),
  [Desinstalar](#desinstalar-1), [Si algo falla](#si-algo-falla-1)
- [Legal](#legal), [Créditos](#créditos), [Descargas oficiales](#descargas-oficiales), [Licencia](#licencia),
  [Para desarrolladores](#para-desarrolladores)

## Jugar en la PC y en el teléfono con la misma partida (Google Drive)

Una sola partida para tu teléfono, tu tablet y tu PC, con Google Drive en el medio. La app no tiene una nube propia ni
sincroniza sola: en el teléfono lo hace una app de sincronización gratuita, y en la PC la partida se lleva y se trae a mano.

- **Entre teléfonos y tablets, sola:** en el juego, **Carpeta de partidas** pone tu partida en una carpeta del teléfono, y
  una app de sincronización (**FolderSync** o **Autosync for Google Drive**) mantiene esa carpeta igual a una de tu Google
  Drive. Paso a paso: [Tener tu partida en la nube](#tener-tu-partida-en-la-nube-google-drive-y-similares).
- **Con el juego de PC, a mano:** el juego de PC todavía no tiene **Carpeta de partidas**. Instala **Google Drive para
  computadoras** en la PC: tu Drive aparece en el Explorador de archivos, así que la carpeta sincronizada del teléfono está ahí.
  - **Del teléfono a la PC:** guarda en el teléfono y deja que termine la app de sincronización. En el juego de PC, **F1**,
    **Sistema**, **Tu partida**, **Importar partida**, y elige el archivo `system` de la carpeta `MHGU save` de tu Drive.
  - **De la PC al teléfono:** en el juego de PC, **F1**, **Sistema**, **Tu partida**, **Exportar partida**, y elige la carpeta
    de Drive que sincroniza el teléfono. En el teléfono, cuando la app de sincronización la haya bajado: engranaje,
    **Sistema**, **Tu partida**, **Importar partida**, y elige el archivo `system` de la carpeta nueva `MHGU_save_...`.
- Juega en un dispositivo a la vez y guarda antes de cambiar. Importar reemplaza la partida del dispositivo al que llega; la
  que reemplaza queda en `save_backups`. Más: [Pasar una partida entre Android y PC](#pasar-una-partida-entre-android-y-pc).

## Android

### Qué ofrece

#### Cacería con controles táctiles

- **Movimiento:** un pad fijo, que no se mueve con el dedo. Arrastra más allá de su borde para correr; con el arma desenvainada eso se desactiva, para que no salgas corriendo en plena pelea. Desliza hacia arriba hasta el círculo chico con un candado que aparece encima del pad, que se ilumina, y levanta el pulgar ahí: la carrera se fija y el cazador sigue corriendo hacia adelante, y giras con la cámara, hasta que vuelvas a tocar el pad o el círculo o desenvaines. Un menú que abres la frena, y desde la 1.2 la carrera sigue al cerrarse el menú (mientras está abierto, la palanca mueve su cursor). Para correr solo mientras mantienes un botón: en el engranaje, **Controles**, **Botones en la pantalla**, desactiva **Correr con la palanca**, y aparece un botón **Correr** sobre los ataques
- **Cámara:** arrastra en cualquier parte de la pantalla para girarla, como en un juego de teléfono. El botón **L** la centra (el doble toque ya no, así uno sin querer no te gira la cámara en plena pelea)
- **Fijar al monstruo:** toca el botón **Fijar objetivo** (una mira con un candado, a la izquierda de **L**) y la cámara sigue girando hacia el monstruo hasta que lo vuelvas a tocar, como en los Monster Hunter más nuevos y en el port de MH4U. Sigue al monstruo que eligió la cámara objetivo del juego, o al más cercano si no eligió ninguno; el botón de objetivo (**ZL**, o el que use tu opción **Tipos de controles** del juego) lo cambia al otro monstruo. Con las **Funciones de los botones L/R** del juego cambiadas, el botón de objetivo y el de **L** se cambian como en el juego: la letra de cada uno muestra qué aprieta. Girar la cámara tú mismo, o apretar **L**, solo la pausa un momento, y solo sigue a un monstruo de tu misma zona. El botón es propio del port y no aprieta ningún botón del juego, así que mantener **L** vuelve a ser la **L** del juego (la barra de objetos con **L** + **Y** / **A**). Se puede mover en el editor de la disposición, ocultar en el engranaje, **Controles**, **Botones en la pantalla**, **Botón de fijar objetivo**, o desactivar el fijado en **Controles**, **Fijar objetivo**
- **Diseño propio para arcos y ballestas:** con uno en la mano, en una cacería, los controles cambian solos: un disparo grande bajo el pulgar, recarga, mira con un toque o apuntado rápido si lo mantienes, fuego agachado, y flechas para la munición (mantén una para seguir cambiando). Si arrastras sobre el disparo mientras lo mantienes, también apuntas. Respeta la opción Bow Controls del juego y se acomoda aparte en el editor
- **La mira del arco y de la ballesta en cualquier dirección:** en el modo de apuntar del arco y la carga desde ahí, y en el apuntado rápido de una ballesta, su mira telescópica y la mira después de un disparo, el arrastre, el giroscopio, el mouse y la palanca derecha de un mando mueven la mira ellos mismos, arriba, abajo y a los costados a la vez, también despacio (la mira del juego iba de a un eje, pasada una zona muerta de media palanca, así que la retícula iba en cuatro direcciones). Con **Apuntar con giroscopio**, toda la carga del arco mantiene el giroscopio, caminando o quieto, y con la opción Bow Controls del juego en Tipo 1 también su mira con R apretado
- **Cambiar munición al deslizar:** además de las flechas, desliza hacia arriba o abajo sobre la barra de objetos. La lista del juego ahora se ve completa, con los nombres de cada munición
- **Disparos con el monstruo fijado:** un disparo desde la postura normal sale hacia el centro de su cuerpo, también si está más alto o más bajo que tú. Para elevar el tiro, una ballesta entra un momento en apuntado rápido. Tu propio apuntado, el fuego agachado y los movimientos de los estilos quedan en tus manos, y sin fijarlo apuntas como siempre
- **Objetos:** la barra queda abajo al centro. Tócala para usar el objeto y deslízala para cambiarlo; un deslizamiento rápido ya no lo usa por error. Mantén el dedo sobre ella para ver los objetos anterior y siguiente, como los muestra el juego mientras se mantiene L: desliza mientras tanto para girarla, y levanta el dedo para cerrarla sin usar nada. Las flechas a sus lados también la giran (para ocultarlas: en el engranaje, **Controles**, **Botones en la pantalla**, **Flechas de la barra de objetos**). En modo gatador, las flechas y el deslizamiento cambian el movimiento de apoyo
- **Rueda de objetos** (1.2; engranaje, **Controles**, **Botones en la pantalla**, **Rueda de objetos**, apagada por defecto): la bolsa como un anillo de 8 lugares, cada objeto siempre en la misma dirección, con los íconos, nombres y cantidades del juego. Se abre con su botón (mantener y deslizar hasta un objeto, o tocar y tocar un objeto) o con una pulsación larga en la barra de objetos; con un mando, con un botón que elijas (**Controles**, **Mando**) y la palanca derecha, y en PC con G y el ratón. **Usar el objeto elegido en la rueda** (apagado por defecto) lo usa en el acto
- **Rueda de objetos: dónde se abre y su tamaño** (1.2.1; **Personalizar controles y HUD**, o **Tamaño de la rueda** y su posición horizontal y vertical en **Controles**, **Botones en la pantalla**): arrastra la vista previa del anillo adonde quieras que se abra y cambia su tamaño (50–120 %); **Restablecer** la vuelve al centro y al 100 %.
- **Hunter Arts:** toca el panel de cada una para usarla. Aprieta lo que usa para esa técnica tu opción **Tipos de controles** del juego (tipos 1 a 4, y también **Funciones de los botones L/R** y **Funciones palanca derecha**), y funciona también con un mando conectado
- **Botones de Artes de caza** (engranaje, **Controles**, **Botones en la pantalla**, apagados por defecto): un botón propio para cada Arte de caza que muestra el panel, ubicado en el editor; un toque hace el arte como un toque en su fila, con tu **Tipo de control**. Desde la 1.2 cada botón es redondo, con un anillo que se llena con el medidor del Arte: hasta que se llena el botón está atenuado y no hace nada, y cuando el Arte está lista el anillo se pone verde. **Ocultar el panel de Artes de caza del juego** (apagado por defecto) deja solo los botones
- **Ataques:** tres disposiciones a elegir: píldora dividida en diagonal, botones separados o una banda en U en la esquina de la pantalla. Con **Seguir en guardia al deslizar** activado (en **Botones en la pantalla**), un pulgar que se desliza de la guardia a los ataques sigue en guardia, para movimientos como el contraataque de la lanza
- **Otros botones:** evasión, guardia y envainar el arma, cada uno con su ícono

#### Menús y comodidad

- **Menús pensados para el pulgar:** al abrirse un menú del juego el diseño no cambia: aparece un pad chico que mueve el cursor, con los botones de página encima. La palanca de movimiento sigue caminando (donde el cazador no puede caminar, como en la caja de objetos de un pueblo o en una tienda, mueve el cursor; donde el juego muestra un modelo, como en la herrería, la palanca y arrastrar lo giran, como con un mando), A y B quedan donde están, y arrastrar en la pantalla también mueve el cursor. El pad se mueve y se cambia de tamaño en el editor como los demás botones. Para ocultarlo: en el engranaje, **Controles**, **Botones en la pantalla**, **Pad de menú**
- El teclado del teléfono sirve para escribir el nombre de tu personaje, y los textos del menú de opciones con **Teclado del teléfono** (Enter acepta; Atrás oculta el teclado y deja lo escrito); las teclas del propio menú quedan para el mando
- El menú de opciones se usa con el dedo y tiene el estilo visual del juego
- **Beber y comer más rápido:** dos trucos opcionales, apagados por defecto, en el engranaje, **Mods y trucos**, **Trucos**. Aceleran la animación x1,7 o x2,5, pero no permiten caminar mientras bebes
- **Enviar todo a la caja:** al terminar una misión, la opción del juego de enviar a la caja de objetos manda todas las recompensas de una vez, como en los juegos más nuevos; lo que no entra en la caja queda en la lista. Apagado por defecto: en el engranaje, **Juego**, **Enviar todo a la caja**. Idea de Alfonso
- **Terminar la espera:** después de una misión, mantén **ZL+ZR** juntos un segundo para terminar la espera antes de volver (el tiempo para tallar), como si se hubiera acabado. En línea termina cuando todos los cazadores con el port los mantuvieron. En el engranaje, **Juego**, **Terminar la espera (mantener)**: ZL+ZR (por defecto), L+R o No, y **Mantener durante** cuánto tiempo
- **Comodidades de los juegos más nuevos,** cada una apagada por defecto, en el engranaje, **Juego**, **Comodidades**: **Moverse corta la pose** (después de una bebida o un filete, moverte o cualquier otra acción corta la pose), **B cancela el afilado** (B rueda y deja de afilar) y **Recompensas sin tiempo** (la pantalla de recompensas no cuenta hacia atrás). Mantener A para recolectar una y otra vez lo hace el propio juego: mantenlo en un punto de recolección
- **Caja de suministros sin espera:** en una misión, cada objeto pasa a la bolsa al instante y se puede sacar el siguiente enseguida (antes era medio segundo cada uno). Las reglas del juego no cambian: el lugar en la bolsa, el máximo por objeto, y en línea el anfitrión sigue repartiendo cada objeto. Siempre activo. Idea de Alfonso
- **Árbol de armas en la herrería:** mientras la herrería muestra un arma (Forjar o Mejorar), un botón redondo en el borde izquierdo, o el clic de la palanca derecha, abre el árbol de esa arma sobre el juego: las que tienes (en la caja o equipada), las anteriores y el paso siguiente de cada una como "?". Solo consulta: se forja en la herrería. **Controles**, **Botones en la pantalla**, **Botón del árbol de armas** saca el botón de la pantalla
- **Árbol de armas: mostrar lo que sigue** (**Ayudas de caza**, apagado por defecto): el árbol de armas nombra cada mejora de la línea, con sus datos y materiales, en vez de un "?" después del paso siguiente
- **Un acceso directo con tu propia imagen:** en el engranaje, **Sistema**, **Acceso directo en el inicio** pone el juego en tu pantalla de inicio con la imagen y el nombre que elijas. El ícono propio de la app queda como está
- **Tus propios trucos y mods:** mira [Trucos y mods](#trucos-y-mods)
- Importa tu partida desde un emulador, desde otro dispositivo o desde el juego de PC, y expórtala para llevarla ahí; trae las misiones de evento que ya tienes; ten tu partida en la nube: mira [Partidas](#partidas)
- El juego se pausa solo cuando sales de la app, y mientras el menú de opciones está abierto si juegas solo
- Vibración al tocar los botones y vibración del juego en el teléfono, con o sin mando

#### Personalización

- Mantén apretado el engranaje para abrir el editor (o **Controles**, **Personalizar controles y HUD**): mueve y cambia el tamaño de cada botón, y mueve, cambia el tamaño u oculta cada parte del HUD del juego: el reloj, la vida y la resistencia, el filo y los indicadores, el grupo, el mapa, la cámara de objetivo, la barra de objetos y las Artes de caza. Fuera de una cacería, unos marcos muestran dónde va cada parte, cada uno con su nombre. Una parte que pongas sobre un botón se marca en rojo, y el botón también; el diseño por defecto no muestra nada en rojo. Cualquier parte se puede ocultar, también la barra de objetos (sin ella, los objetos se eligen y se usan solo con los botones del juego, no con los dedos)
- **Tamaño del HUD** (**Gráficos y audio**, **Pantalla y HUD**): todo el HUD de caza más chico, de 60 a 100 %, cada parte hacia su esquina, además del tamaño propio de cada parte. Se aplica al momento
- **Botón del mapa:** en una cacería, un botón en el borde izquierdo oculta el minimapa y lo vuelve a mostrar (el Mapa del HUD, como **Ocultar** en el editor). Muévelo, cámbiale el tamaño o ponle una imagen en el editor; **Controles**, **Botones en la pantalla**, **Botón del mapa** lo saca de la pantalla
- El panel del editor se aparta de lo que estás colocando: arrástralo por su título (las agarraderas de sus extremos). Toca su título y - / + o un pellizco lo achican, hasta un 60 %. Queda donde lo dejes, y del mismo tamaño
- **Perfiles de controles:** 10 espacios, cada uno con un diseño entero: los botones, el HUD en sus dos versiones, el lugar del contador de FPS, y los botones de abajo. En el editor, **Perfil** los abre: **Cargar** uno, **Guardar aquí** el diseño que estás editando, empezar uno **Nuevo** de cualquiera de los dos tipos, o **Borrar** uno; reemplazar o vaciar uno pide un segundo toque. **Guardar** en el editor juega con el perfil que estás editando. Se guardan en la carpeta `layout profiles` de tu carpeta de partidas (o en la de la app si no elegiste una), así que van con tus partidas a tus otros dispositivos y quedan si desinstalas la app. Tu diseño de antes es el perfil 1, sin cambios. Diseñado por tabarong. **Exportar** e **Importar** (**Controles**, **Perfiles de controles**, un perfil) ponen un perfil en un .zip con sus imágenes y sus botones combinados y lo traen de vuelta, para compartirlo o llevarlo a otro dispositivo; una imagen con un nombre ya usado entra con otro nombre. Dejar un perfil sin guardar ya no lo vacía, y el editor pregunta antes de que **Cargar** o **Nuevo** descarten cambios sin guardar. Desde la 1.2, **Importar de otro juego** (la página de un perfil) trae un perfil del port de MHXX, MH4U o MH3U que esté en este equipo (`Documents/<juego>/profiles`, la carpeta de khorne-ports, o un .zip que hizo su **Exportar**) y lista los controles que este juego no tiene; cada port deja una copia de sus perfiles en `Documents/<juego>/profiles` para los otros
- **Diseño de emulador:** cualquier perfil puede serlo: **A**, **B**, **X** e **Y** en rombo, la cruceta, los gatillos, **+** y **-**, y los clics de las palancas, cada uno aprieta solo su botón del juego, como el pad en pantalla de un emulador, con el estilo de botones del port. Mueve, cambia el tamaño y oculta cada uno en el editor (**Ocultar** / **Mostrar**); arrastrar la pantalla sigue girando la cámara
- **Botones que quedan apretados:** toca un botón en el editor y activa **Mantener**: en el juego, un toque lo deja apretado y el siguiente lo suelta. Un botón mantenido se ve encendido, con un candado chico
- **Tus propias imágenes:** toca un control en el editor y elige **Imagen** para ponerle una imagen tuya (**Agregar imágenes** copia archivos PNG, JPG o WebP de tu teléfono). Todo control que ubica el editor acepta una: los botones, la palanca (su base y su centro, cada uno con la suya), las dos crucetas, el candado de carrera, las flechas de la barra de objetos, la píldora de ataques, la banda de la esquina y el pad de menú. Tu imagen es todo el aspecto del control: solo se dibuja tu PNG, un poco más chico y más oscuro mientras lo aprietas. Lo que agregues es tu responsabilidad
- **Juegos de imágenes, por nombre y por arma:** una imagen con el nombre de un botón va sola a ese botón al agregarla: `<botón>.png`, como `attack.png`, `dodge.png`, `guard.png`, `sheathe.png`, `stick.png`, `stick_knob.png`, `menupad.png`, `ml.png` o `combo1.png` (la ventana **Imagen** del editor dice el nombre de cada botón). Con un arma adelante, `<arma>-<botón>.png`, se ve solo con esa arma en la mano: `gs`, `ls`, `sns`, `db`, `hammer`, `hh`, `lance`, `gl`, `sa`, `cb`, `ig`, `lbg`, `hbg`, `bow` (por ejemplo `gs-attack.png`, `bow-fire.png`). En Android, **Agregar imágenes** toma una carpeta entera de una vez; en PC, varios archivos. Los nombres son los mismos en los ports de MHGU, MHXX, MH4U y MH3U, así un juego se puede compartir (exporta un perfil para compartirlo con sus imágenes)
- **Una imagen en cada botón:** las pestañas del pad del menú (L, R, ZL, ZR) y Menos también llevan una, y el editor las mueve y les cambia el tamaño por separado. **Letras**, en la ventana **Imagen**, dibuja las letras de un botón (A+X) sobre tu imagen
- **Nombres de perfiles:** la página de un perfil, **Nombre**: un nombre tuyo (Arco, Lanza, Emulador...), que se ve en las listas
- **Botón de correr solo** (engranaje, **Controles**, **Botones en la pantalla**, apagado por defecto): un toque arranca una carrera que sigue sola; otro toque, la palanca, el arma o un menú la terminan
- **El contador de FPS** se puede arrastrar a cualquier lugar en el editor; **Restablecer** lo devuelve arriba
- **Cámara solo en la mitad derecha** (**Controles**, **Controles táctiles**, apagado por defecto): arrastrar gira la cámara solo en la mitad derecha de la pantalla, así un toque errado cerca de la palanca no la mueve
- **Palanca flotante:** en el engranaje, **Controles**, **Controles táctiles**, activa **Palanca flotante** y la palanca de movimiento aparece donde apoyas el pulgar cerca de ella, y vuelve al levantarlo. Desactivada por defecto
- **Ocultar los controles:** mantén un dedo quieto un momento en un lugar vacío (sin botón) y se ocultan todos los controles táctiles, para las escenas o capturas limpias; hazlo otra vez en cualquier lugar para que vuelvan. Arrastrar la cámara, mantener un botón o un segundo dedo nunca los ocultan. Activado por defecto; se apaga en **Controles**, **Controles táctiles**, **Pulsación larga oculta los controles**
- **Deslizar entre botones:** un pulgar que se desliza de un botón a otro deja los dos apretados, como dos dedos (R a X es R + X, R a B es R + B); al volver al primero, ese solo. Activado por defecto: **Controles**, **Botones en la pantalla**, **Deslizar entre botones: los dos apretados**
- Una parte que moviste queda donde la pusiste: una línea de chat, el apuntado de un arco o de una ballesta y el sello de Quest Complete ya no la devuelven al lugar del juego, y no salta cuando se abre un menú del juego. Una parte que quedaría sobre la ventana de ese menú se oculta hasta que el menú se cierra
- La interfaz del juego se reacomoda para no quedar bajo los pulgares (**Acomodar el HUD para el táctil**). Desactivado, el HUD es el mismo que con un mando. El botón **HUD: mando** del editor acomoda el HUD que se ve con un mando, sin conectar uno, y la B de un mando cierra el editor sin guardar
- Opacidad de los controles y velocidad de la cámara ajustables, y **Suavizado de la cámara** (**Controles**, apagado por defecto): el giro de la cámara al arrastrar entra de a poco, y llega entero. **Temblor de la cámara** (**Controles**, apagado por defecto) sacude la cámara de la cacería mientras el juego vibra (un rugido, un golpe fuerte)
- **Botones en pantalla:** en el engranaje, **Controles**, **Botones en la pantalla**, elige cuáles se ven. Puedes sumar L, ZL, ZR, -, la cruceta y los clics de las palancas, que vienen ocultos (la cruceta deja su lugar al pad de menú mientras hay un menú del juego abierto). En el pueblo ZL aparece siempre, porque abre el menú multijugador. En los menús del juego también puedes sumar ZL y ZR (**ZL en los menús**, **ZR en los menús**), que algunos menús usan para cambiar de sección o ver más información
- **Botones combinados:** en esa misma pantalla, crea hasta 15 botones propios que aprietan varios a la vez, como A+X; cada perfil de controles guarda los suyos. Se ubican con el editor, y cada uno puede ir en cualquier botón del mando: A, B, X e Y (por su lugar), L, R, ZL, ZR, Más, Menos, la cruceta, los clics de las palancas, las paletas o el panel táctil. **Apretar un botón del mando** toma también uno que el mapa del mando no nombra, como algunas paletas en Android. Ese botón aprieta entonces el combinado en vez del suyo

#### Pantalla y rendimiento

- Hasta 120 fps en teléfonos potentes, con límite de FPS configurable (desde 15)
- Llena toda la pantalla, desde teléfonos ultra anchos hasta consolas portátiles 4:3
- Resolución 3D ajustable, cualquier porcentaje del 10 % al 200 % (izquierda y derecha la cambian de a uno; un toque ofrece los habituales y un **Tamaño exacto**), para ganar rendimiento en equipos modestos. El HUD y los textos se dibujan a ese tamaño también, así que se suavizan con ella, salvo con el **modo gama baja** o FSR: dibujarlos al tamaño completo de la pantalla sobre una imagen más chica le cuesta a la GPU de un teléfono débil más de lo que gana
- **Por encima de 100 %** la imagen 3D se dibuja más grande y se achica hasta la pantalla: más nítida, pero usa más GPU y memoria, y puede bajar los FPS, calentar el teléfono o cerrar el juego. Bajo tu responsabilidad: el valor se pone en rojo
- **Filtro de escalado** (engranaje, **Gráficos y audio**): cómo se agranda a la pantalla una resolución 3D por debajo de 100 %. **Suave** (por defecto) mezcla sus píxeles; **Nítido (vecino más cercano)** deja cada uno como un bloque nítido, como en el port de MH4U, y se ve más parejo a 50 %. No se usa mientras FSR está activo. **FSR 1** (AMD FidelityFX Super Resolution 1, apagado por defecto) rearma la imagen más chica con bordes más nítidos, con su propia **Nitidez de FSR 1**; el HUD queda nítido encima, y funciona también en Vulkan 1.1. **SGSR 1** (Snapdragon Game Super Resolution 1) hace lo mismo en una sola pasada, más liviano que FSR 1, en cualquier GPU, con su propia **Nitidez de SGSR 1**
- **Sombras:** apágalas para ganar velocidad, en el engranaje, **Gráficos y audio**, **Sombras**. En un Moto g06 bajó cerca de un 15 % el trabajo de la GPU por cuadro en una cacería
- **Modo gama baja:** para teléfonos débiles. Apaga el bloom, el desenfoque de profundidad y las sombras, usa texturas más livianas y mantiene el HUD nítido sobre una imagen 3D más chica
- **Modo tostadora:** la tercera opción del modo gama baja, para los teléfonos más débiles y para la batería: resolución 3D al 25 %, 30 fps, sin reverberación ni pasto, y el HUD y las texturas todavía más livianos. En un Moto g06 se mantuvo en 30 fps y gastó cerca de un tercio menos de energía que el modo gama baja a 60 fps
- **Bloom**, **Profundidad de campo** y **Reverberación** (engranaje, **Gráficos y audio**, **Imagen y sonido**): interruptores propios. Apagados, la GPU o el procesador trabajan menos
- **Color** (engranaje, **Gráficos y audio**, **Color**): tono, temperatura, tinte, brillo, contraste, saturación y gamma de la imagen del juego (también su HUD y sus menús, nunca los controles táctiles ni este menú), todo en 0, sin cambio, por defecto, con **Restablecer el color**. En una pantalla con HDR10, **Salida HDR** (apagada por defecto, necesita reiniciar) hace brillar más las partes claras de la imagen; todavía sin probar en un teléfono con HDR. **Preset 1** a **Preset 3**, en la misma página, guardan un ajuste de color cada uno: **Guardar el color actual aquí**, y **Usar** lo trae de vuelta
- **Viñeta** (engranaje, **Gráficos y audio**, **Color**, apagada por defecto): las esquinas de la imagen más oscuras, de 0 a 100, nunca los controles táctiles ni este menú
- **Límite de calor** (Android; engranaje, **Gráficos y audio**, y en la pantalla de creación, el mismo ajuste): **Normal**, para teléfonos; **Alto (ventilador)**, solo para equipos con ventilador como las consolas portátiles: el juego no manda sus hilos a los núcleos de ahorro y pide más velocidad antes, y la creación en el teléfono aguanta un escalón de calor más y pausa con la batería a 52 °C en vez de 47 °C (en un teléfono sin ventilador puede calentarse demasiado y gastar la batería más rápido: bajo tu responsabilidad); o **Sin límite** (1.2), con su aviso en rojo: la app no afloja nada por el calor (el juego pide más velocidad todavía antes, y la creación usa todos sus compiladores y nunca se pausa por el calor de la batería), bajo tu riesgo: el equipo puede calentarse mucho y gastar mucha más batería. Android y el fabricante frenan por su cuenta un equipo que se calienta demasiado, diga lo que diga este ajuste; eso no se puede quitar desde la app
- **Pasto** (engranaje, **Gráficos y audio**): apagado, se omiten el pasto alto y el follaje de los mapas; más rápido donde hay mucho (la zona 8 del Pantano)
- **Efectos** (engranaje, **Gráficos y audio**): apagados, se omiten los efectos de partículas del juego (golpes, chispas, fuego, alientos, polvo, lluvia); más rápido donde hay muchos. También desaparecen los efectos que avisan del ataque de un monstruo: eso queda en tus manos
- **Borrar la caché de shaders** (engranaje, **Gráficos y audio**, **Avanzado**): el próximo inicio borra los shaders que el juego armó y guardó y los vuelve a armar, para una imagen que muestra algo mal después de actualizar el driver de la GPU o de un cierre. Mientras se arman, un cartel chico dice cuánto falta
- Contador opcional de FPS y temperatura
- Usa menos memoria en dispositivos con GPU Mali y en teléfonos con poca RAM
- La pantalla sigue tu límite de FPS: a 60 FPS corre a 60 Hz aunque admita 120
- **Si tu teléfono calienta, baja el límite de FPS.** Es lo que más ayuda: de 120 a 60 consumió entre un cuarto y un tercio menos en un Galaxy S25 Ultra, y de 60 a 30 un quinto menos en un Moto g06
- En GPU Mali las texturas se decodifican en varios núcleos, para reducir los tirones
- **Driver de GPU propio:** en cualquier GPU y bajo tu propio riesgo. En el engranaje, **Gráficos y audio**, **Avanzado**, **Driver de GPU**, agrega un .zip con `meta.json` y la librería. Por defecto se usa el del sistema, y si uno falla al arrancar o no carga, la app vuelve sola a ese y te avisa. El registro y la pantalla de error dicen qué driver se usa
- **Texturas a tamaño completo** (**Gráficos y audio**, **Avanzado**, apagado por defecto; solo en equipos con menos de 5 GB de memoria): las texturas 3D conservan su tamaño más grande, bajo tu responsabilidad: más memoria, y el juego se puede cerrar. Necesita reiniciar
- **Sonido en las grabaciones de pantalla** (**Gráficos y audio**, **Imagen y sonido**, apagado por defecto): para los teléfonos cuya grabación de pantalla no graba el sonido del juego. Desde el próximo inicio
- **Números de daño** (**Gráficos y audio**, **Pantalla y HUD**, apagados por defecto): cada golpe tiene su número, también en los monstruos chicos. **Color de los números de daño**, **Por golpe**, muestra el punto débil en naranja, las partes duras en gris, el daño fijo en verde azulado, una chispa roja en los críticos y el daño del elemento como un segundo número más chico; **Estilo de los números de daño** es **Clásico**, **Con contorno**, **Compacto** o **Ráfaga** (una seguidilla de golpes se suma en un solo número)
- **Corrección de Adreno:** en una Adreno con driver Vulkan 1.1 y resolución 3D baja, la app deja MSAA 2x para que la imagen no se repita en grilla. Si se ve oscura o parpadea, o para ganar velocidad, ponla en **Off** en el engranaje, **Gráficos y audio**, **Avanzado**

#### Con un mando

- Los controles táctiles se ocultan apenas conectas uno y vuelven cuando lo desconectas, sin reiniciar
- El engranaje queda siempre en pantalla, así que siempre puedes abrir las opciones. También puedes apretar **+** y **-** juntos
- El clic de la palanca derecha fija al monstruo (con el **Tipo de control 3** del juego, cuyo clic cambia el objetivo, mantenla apretada). Mientras está fijado, aparece un candado junto al ícono del objetivo, y los disparos de una ballesta apuntan al cuerpo del monstruo, igual que con los controles táctiles
- **Cualquier mando:** si el juego no lee bien el tuyo, entra al engranaje, **Controles**, **Mando**, **Mapear un mando**, y aprieta cada botón una vez. Queda guardado para ese modelo. Si un mando no se puede leer hasta mapearlo, la app te avisa al conectarlo
- **Zona muerta de las palancas** (engranaje, **Controles**, de 0 a 30 %, 10 % por defecto): cuánto tiene que moverse una palanca para que cuente, como en los ports de MHXX, MH4U y MH3U. Más si las palancas de tu mando se mueven solas; menos para sentir el movimiento más pequeño

### ¿Qué tan bien corre?

Medido con el contador en pantalla. En la columna del modo gama baja, la imagen 3D está al 40 % y el límite de FPS se subió, salvo en la sesión de 5 minutos, que usó el límite de 30 que pone el modo:

| Dispositivo | Chip | GPU | RAM | Normal | Modo gama baja |
|---|---|---|---|---|---|
| Galaxy S25 Ultra | Snapdragon 8 Elite | Adreno 830 | 12 GB | 120 fps | 120 fps en el pueblo |
| Anbernic RG406V | Unisoc T820 | Mali-G57 | 8 GB | 48 fps a resolución completa, 60 fps al 50 % | 60 fps |
| moto g06 power | MediaTek MT6769 | Mali-G52 MC2 | 4 GB | 16 fps a resolución completa, hasta 28 fps al 50 % | 45 fps; 30 fps estables en una sesión de 5 minutos |

En un teléfono con 4 GB de RAM, cierra las otras apps antes de jugar: Android puede cerrar el juego si se queda sin memoria.
Para que vaya más rápido, activa el modo gama baja: entra al engranaje, **Gráficos y audio**, **Modo gama baja**, guarda y reinicia el juego. Pone la resolución 3D al 40 % y el límite en 30 fps, y puedes cambiar los dos. Cuesta algo de nitidez: el juego se ve más suave.

### Qué necesitas

- **Un dispositivo Android:** Android 9 o superior (en Android 9 es experimental: no se pudo probar en uno), de 64 bits, con Vulkan 1.2. Casi cualquiera de los últimos años. Con Vulkan 1.1 funciona de forma experimental. En procesadores anteriores a 2018 la app adapta el código del juego la primera vez que arranca, unos segundos.
  Un teléfono con un Android de 32 bits (muchos teléfonos con Android Go) no puede instalar la app: Android dice algo
  sobre "ABI". Una actualización no puede cambiar eso.
- **Unos 13 GB libres** en el dispositivo.
- **Opcional: una PC con Windows o Linux,** solo para la instalación, con unos 10 GB libres. Sin PC, la app crea el
  código del juego en el mismo teléfono (Paso 2): entonces necesita unos 2 GB más libres mientras trabaja, internet la
  primera vez, y tiempo.
- **Tu propia copia del juego,** actualizada a la versión 1.4.0.

### Instalación

Son tres pasos, y se hacen una sola vez. En resumen:

1. Pon las carpetas `exefs` y `romfs` de tu juego en una misma carpeta.
2. Crea el código del juego, dos archivos, en esa carpeta: en el teléfono, desde la app, o en una PC con la herramienta
   de la misma versión que tu APK.
3. Instala el APK y elige la carpeta en la app (en el teléfono, primero se elige la carpeta y la app ofrece crear ahí
   el código del juego).

¿Algo salió mal? La mayoría de los problemas están en [Si algo falla](#si-algo-falla), con qué hacer.

#### Paso 1: Consigue los archivos de tu juego

Necesitas dos carpetas de tu propio juego: `exefs` y `romfs`. Deben incluir la actualización 1.4.0.

Si tu copia está en el emulador Ryujinx en tu PC:

1. Asegúrate de que el juego tenga aplicada la actualización 1.4.0.
2. Haz clic derecho en el juego, entra a **Extract Data** y extrae **ExeFS** y después **RomFS** en una carpeta vacía.

Deja las dos en una misma carpeta, por ejemplo `C:\MHGU`:

```
MHGU
├─ exefs
└─ romfs
```

Revísala: `romfs` tiene 35.531 archivos y ocupa unos 12,3 GB. Los archivos del juego sacados de otros lados suelen venir
incompletos o dañados: entonces partes del juego se ven negras, se cierra, o la app dice que faltan archivos. Usa los de tu
propia copia.
Cuando el juego abra, engranaje → **Sistema** → **Tu partida** → **Verificar archivos del juego** lee todos los archivos
(unos minutos) y te dice qué falta, qué está cortado, qué cambió o es de otra versión, y qué hacer.

Este proyecto no explica cómo volcar un juego de tu consola y no ofrece archivos del juego, keys ni enlaces a ellos.

#### Paso 2: Crea el código del juego

La app no trae código del juego, así que creas el tuyo a partir de tu copia, una sola vez. No se envía nada a ningún
lado. Hay dos formas: en el teléfono, sin PC, o en una PC (más rápido).

**En el teléfono.** Copia la carpeta `MHGU` con `exefs` y `romfs` al teléfono, instala el APK (Paso 3) y elige la
carpeta. La app dice que falta el código del juego: toca **Crear en este teléfono** y después **Crear**. Más tarde
también está en el engranaje, **Sistema**, **Código del juego**, **Crear el código del juego**.

- La primera vez descarga sus herramientas, unos 100 MB: Python desde python.org y Zig, un compilador de C, desde PyPI.
  Las dos son software libre, se comprueban antes de usarse, y nunca se descarga nada del juego.
- Necesita unos 2 GB libres mientras trabaja; al terminar quedan solo las herramientas (unos 200 MB), y **Borrar las
  herramientas** también las quita.
- Dentro de la app tardó unos 17 minutos en una Anbernic RG406V (gama media, Mali-G57) y unos 30 en un Galaxy S25
  Ultra con sus pausas por calor; en un teléfono de gama baja debería tardar hasta unas 2 horas. Sigue con la pantalla
  apagada o en otra app, con su avance en una notificación, y si se corta (el teléfono se reinicia, se cierra la app)
  sigue desde donde quedó.
- El teléfono se calienta: déjalo cargando, sin funda si puedes. Caliente, va más despacio; muy caliente, espera hasta que
  se enfría.

Cuando dice que está listo, `libmhgugame.so` y `libmhgugame.id` están en tu carpeta, y **Jugar** abre el juego.

**En una PC:**

1. Instala [Python](https://www.python.org/downloads/). En Windows, marca **Add python.exe to PATH** en el instalador.
2. Baja la herramienta de la misma versión que tu APK: en [Releases](../../releases/latest), en **Assets**, haz clic en
   **Source code (zip)**.
3. Descomprímelo entero (en Windows: clic derecho en el ZIP, **Extraer todo**). Abre la carpeta descomprimida y entra a
   `tools`. Deja `build_game.py` ahí: necesita las otras carpetas de la descarga a su lado.
4. Windows: haz clic en la barra de direcciones de esa ventana, escribe `cmd` y presiona Enter. Linux: abre una terminal en esa carpeta.
5. Escribe esto, con tu propia carpeta, y presiona Enter:

   ```
   python build_game.py --android C:\MHGU
   ```

   Esto va en la ventana negra que abrió `cmd` (el Símbolo del sistema), no dentro de la ventana de Python (IDLE, o una
   que dice Python 3.x con `>>>`): ahí solo contesta `SyntaxError`. Sin escribir nada: haz doble clic en `build_game.py`,
   arrastra la carpeta del juego a la ventana que se abre y presiona Enter.

La primera vez descarga el compilador de Android de Google (unos 1,8 GB). Después trabaja solo: unos 6 minutos en una PC
rápida, más en una lenta. Cuando diga **Done**, tu carpeta tendrá dos archivos nuevos:

```
MHGU
├─ exefs
├─ romfs
├─ libmhgugame.so
└─ libmhgugame.id
```

**Estos archivos salen de tu juego: guárdalos para ti y no los compartas.**

¿También juegas en PC? Quita `--android`: una sola corrida crea el código del juego para los dos, y agrega además
`mhgugame.dll` y `mhgugame.id`. Entonces también descarga llvm-mingw, el compilador del juego de PC (unos 150 MB), y tarda
unos minutos más. Si lo vuelves a hacer, conserva lo que ya está creado y al día.

**Carpeta visible** (en la pantalla de creación): `Documents/MHGU`, o una carpeta que elijas, guarda las descargas del
creador (`tools`: Python y Zig no se vuelven a bajar después de reinstalar, o en otro teléfono con una copia de la
carpeta), copias de los registros (`logs`) y las copias de tu partida (`backups`), en una carpeta que abre cualquier
administrador de archivos (Android/data no se puede abrir en la mayoría de los teléfonos). Necesita acceso a todos los
archivos (Android 11 o más nuevo) o el permiso de almacenamiento (Android 10 o más viejo); sin él todo queda en la
carpeta de la app, como antes. El **Límite de calor** también está en esa pantalla.

**Copias de tu partida:** en el primer arranque después de instalar o actualizar, y una vez por día mientras tu partida
está en la carpeta propia de la app (desinstalar la borra), la app la copia a `backups` de la carpeta visible (sin
acceso a ella, a `save_backups` de la app). Se guardan las últimas 5 de cada tipo.

#### Paso 3: Instala

1. Copia la carpeta `MHGU` completa a tu dispositivo, por ejemplo con un cable USB. Puede ir en cualquier lugar de la memoria o de
   una tarjeta SD, menos dentro de `Android/data`. Espera a que termine la copia: `romfs` también tiene que ocupar unos
   12,3 GB en el dispositivo.
2. En tu dispositivo, descarga el APK desde [Releases](../../releases/latest) y ábrelo. Android puede pedirte permitir la instalación
   de apps desde el navegador. Si tenías una copia de la app bajada de otra página, Android no instala esta encima: mira
   [Pasarte a la app oficial](#pasarte-a-la-app-oficial).
3. Abre **MHGU**, toca **Dar permiso y elegir carpeta** y activa el acceso a los archivos cuando Android lo pida. El juego solo lee esa carpeta.
4. Busca tu carpeta `MHGU` (aparece con un ✓) y toca **Usar esta carpeta**. La app tiene su propio explorador; si prefieres el de Android, toca **Selector de Android**.

La app revisa la carpeta, te dice exactamente qué falta si algo está mal y arranca el juego.

Tus partidas y ajustes se guardan aparte, en `Android/data/com.mhgu.recomp/files`. Para elegir otra carpeta después: engranaje,
**Sistema**, **Tu partida**, **Carpeta del juego**.

### Partidas

#### Importar tu partida

Puedes traer tu partida desde un emulador, desde otro dispositivo o desde el juego de PC:

1. Busca el archivo `system` de tu partida. En Ryujinx: clic derecho en el juego, **Open User Save Directory**. En yuzu: clic derecho
   en el juego, **Open Save Data Location**. Desde el juego de PC: expórtala ahí (mira [Partidas en PC](#partidas-1)).
2. Copia ese archivo a tu dispositivo, por ejemplo a Descargas.
3. En el juego, entra al engranaje, **Sistema**, **Tu partida**, **Importar partida**, y elige el archivo.

Se reemplazan todos los personajes del dispositivo y el juego se reinicia. Tu partida anterior queda guardada en
`Android/data/com.mhgu.recomp/files/MHGURecomp/save_backups`.

#### Exportar tu partida

Para llevar tu partida a un emulador, a otro dispositivo o al juego de PC:

1. En el juego, guarda. Después entra al engranaje, **Sistema**, **Tu partida**, **Exportar partida**, y elige una carpeta.
2. Ahí se crea una carpeta `MHGU_save_...` con los archivos `system` y `system_backup`. Pásala a tu PC.
3. En Ryujinx: clic derecho en el juego, **Open User Save Directory**. En yuzu: clic derecho en el juego, **Open Save Data Location**.
4. Guarda una copia de lo que haya ahí y copia los dos archivos.

#### Pasar una partida entre Android y PC

La partida es la misma en los dos, así que puedes llevarla en cualquier sentido:

- **Del teléfono a la PC:** en el teléfono, **Exportar partida** y copia la carpeta `MHGU_save_...` a la PC. En el juego de
  PC, **F1**, **Sistema**, **Tu partida**, **Importar partida**, y elige el archivo `system` de esa carpeta.
- **De la PC al teléfono:** en el juego de PC, **F1**, **Sistema**, **Tu partida**, **Exportar partida**, y copia el archivo
  `system` al teléfono. En el teléfono, **Importar partida** y elígelo.

Importar reemplaza todos los personajes del dispositivo al que llega, y la partida que reemplaza queda en una copia, como arriba.

#### Elegir dónde se guarda tu partida

La partida está en la carpeta propia de la app, salvo que elijas otra; por ejemplo, una carpeta que una app de
sincronización (Syncthing, FolderSync y similares) comparta con tus otros dispositivos. Ve al engranaje, **Sistema**, **Tu
partida**, **Carpeta de partidas**, y elige la carpeta:

- Tu partida va en una carpeta llamada `MHGU save` dentro de la que elijas, así una sola carpeta compartida sirve para la de
  MHGU y la de MH4U para Android (`MH4U save`). Una carpeta que ya tiene una partida, como la que hace **Exportar partida**,
  se usa tal cual.
- Tu partida se copia ahí antes de cambiar nada. Si la carpeta ya tiene una partida, eliges cuál se queda; la otra queda
  guardada en una copia, en `save_backups`, en la carpeta propia de la app.
- El juego se reinicia para usar la carpeta: guarda antes. **Usar la carpeta propia del juego**, en la misma pantalla, vuelve
  atrás.
- En dos dispositivos, caza en uno a la vez y deja que la app de sincronización termine antes de abrir el juego en el otro.

**khorne-ports** (1.2): **Usar khorne-ports (sincronizar)**, en la misma pantalla, pone la partida en `khorne-ports/MHGU`,
en el almacenamiento del teléfono: una carpeta para las partidas de todos los ports (MHGU, MHXX, MH4U, MH3U), para que una
app de sincronización la lleve entre tus PC y teléfonos. Antes se copia, se comprueba y se respalda la partida
(`save_backups`); si la carpeta ya tiene otra partida, se muestran las dos (los nombres de los cazadores, la fecha y el
tamaño) y eliges. Si otro port ya usa khorne-ports, el inicio del juego lo ofrece. **Sincronizar entre dispositivos** lo
explica paso a paso, y el MHGU para PC tiene el mismo botón.

Al arrancar, el juego revisa la carpeta. Si no llega a ella, si está vacía pero tenía una partida, si la app de
sincronización guardó dos versiones de la partida o si otro dispositivo tiene el juego abierto, te lo dice y te deja elegir
qué hacer. Si al guardar no se puede llegar a la carpeta, esa partida queda en el dispositivo y el próximo arranque te
pregunta cuál conservar.

#### Importar DLC y misiones de evento

El menú **Descargas** del juego no llega a su servidor desde esta app, así que las descargas (misiones de evento y de
desafío, packs de objetos, Felynes) vienen de una partida que ya las tenga: la tuya, de un emulador o de una copia de tu
consola. La app no incluye ni descarga ninguna: las traes tú, bajo tu responsabilidad.

1. Busca el archivo `system` de esa partida (Ryujinx: clic derecho en el juego, **Open User Save Directory**; yuzu y sus
   sucesores: clic derecho en el juego, **Open Save Data Location**) y cópialo a tu dispositivo, por ejemplo a una carpeta
   `Download/MHGU descargas`.
2. En el juego, ve al engranaje, **Mods y trucos**, **DLC y misiones de evento**, **Importar DLC y misiones de evento**, **Elegir carpeta**, y elige esa
   carpeta. La app revisa el archivo y te dice cuántas misiones de evento y de desafío tiene.
3. Toca **Importar y reiniciar**. Primero tu partida se copia a `save_backups`; el juego se reinicia y tu partida recibe las
   descargas.

- Tus cazadores y todo lo demás de tu partida quedan como están: solo entran las descargas, y solo a una partida que todavía
  no tenga ninguna propia. Una partida que ya tiene algunas conserva las suyas, y la app te lo avisa.
- **Contenido extra** (engranaje, **Juego**) tiene que estar activado, como viene.
- Los archivos de DLC propios del juego (`DLC.dlcp`) no sirven de esta forma: el juego solo los toma con su menú
  **Descargas**, que necesita sus servicios en línea.

#### Tener tu partida en la nube (Google Drive y similares)

La app no tiene una nube propia, y no le hace falta: **Carpeta de partidas** funciona con cualquier app que mantenga una
carpeta del teléfono igual a una carpeta de tu nube. Paso a paso, con Google Drive:

1. Instala una app de sincronización que mantenga igual una carpeta del teléfono y una de Google Drive en los dos sentidos
   (sincronización bidireccional), por ejemplo **FolderSync** o **Autosync for Google Drive**. La app de Google Drive por sí
   sola no sincroniza carpetas del teléfono.
2. Con el administrador de archivos del teléfono, crea una carpeta para tus partidas, por ejemplo `Partidas` en la memoria del
   teléfono (no dentro de `Android/data`).
3. En el juego, guarda. Después ve al engranaje, **Sistema**, **Tu partida**, **Carpeta de partidas**, y elige esa carpeta. El juego
   se reinicia, y tu partida queda en una carpeta `MHGU save` dentro de ella.
4. En la app de sincronización, une esa carpeta con una carpeta nueva de tu Google Drive. Elige sincronización
   **bidireccional**, que sincronice cuando cambian los archivos (o cada pocos minutos), y deja apagada toda opción que borre o
   mueva los archivos después de sincronizar. Deja que termine la primera sincronización: `MHGU save` aparece en tu Drive.
5. En tu otro teléfono o tablet: instala esta app y la de sincronización, une la misma carpeta de Google Drive con una carpeta
   de ahí, y espera a que baje `MHGU save`. Después, en el juego, **Carpeta de partidas**, y elige esa carpeta: el juego usa
   la partida que está ahí.
6. Desde entonces, caza en un dispositivo a la vez, y antes de abrir el juego en el otro, fíjate que la app de sincronización
   haya terminado en los dos.

Si alguna vez la app de sincronización guarda dos versiones de la partida, o el otro dispositivo todavía tiene el juego
abierto, el juego te lo dice al arrancar y te deja elegir; la partida que no se queda va a `save_backups`. MH4U para Android
guarda su partida de la misma forma (`MH4U save`), así una sola carpeta sincronizada sirve para las dos. El juego de PC
todavía no tiene **Carpeta de partidas**: lleva la partida entre el teléfono y la PC con **Exportar partida** e **Importar
partida** (mira [Pasar una partida entre Android y PC](#pasar-una-partida-entre-android-y-pc)).

### Trucos y mods

- **Trucos:** archivos `.txt` en el formato de Atmosphere, para la versión 1.4.0 (su id de compilación es `FB08F1D20FD1204F`). En el engranaje, **Mods y trucos**, **Trucos**, **Agregar trucos**, elige el archivo y activa cada uno en esa misma página. Entran apagados.
- **Mods:** la carpeta de un mod con `romfs` o `exefs` adentro, o un `.zip` de esa carpeta. En el engranaje, **Mods y trucos**, **Mods**, **Agregar un mod**. Después se ordenan y se activan en esa página.
- **Los ajustes de los plugins de Forge sin teclado:** cuando un mod trae plugins de Forge, aparece **Menú de Forge (plugins)** en el engranaje, **Mods y trucos**. Abre el menú de Forge, más grande y desplazable con el dedo; su x o la tecla Atrás lo cierran, y un campo de texto abre el teclado del teléfono. Funcionan los plugins hechos para Forge 2.0, y también los de 1.x; cuando se llenan los primeros 26 MiB de los plugins, los siguientes van a una segunda zona de 64 MiB. Los plugins son obra de otros: los usas bajo tu propia responsabilidad.
- También puedes copiarlos tú a la carpeta del juego, en carpetas `cheats` y `mods` junto a `exefs` y `romfs`. El juego los lee al arrancar.
- Los trucos y mods que cambian el código del juego funcionan, pero esa parte del juego corre más lenta. En línea, usa trucos solo si todos en la sala están de acuerdo. Desde la 1.2 el intérprete toma hasta 8192 funciones del juego (antes 512), así varios mods de código grandes juntos (más de mil parches) funcionan todos, bajo tu riesgo; si alguna vez se llena, el registro lo dice una vez.
- **Los packs de texturas HD** también son mods: los hechos para los emuladores, que reemplazan los archivos `.tex` del juego en una carpeta `romfs`, cargan tal como vienen. Sus texturas ocupan memoria del teléfono a medida que se dibujan: en un teléfono con poca RAM un pack grande puede cerrar el juego. El registro dice cuántas texturas tiene cada mod y cuánto pesan. Esta app no trae ningún pack.

### Multijugador

Se juega en las salas del propio juego: en la misma Wi-Fi, o por internet con un servidor de salas. Los teléfonos y las PC
se encuentran en las mismas salas.

#### Jugar en línea, paso a paso

1. Todos actualizan la app a la versión más nueva, de [Releases](../../releases/latest). Generar una clave y compartirla en
   el chat la necesitan.
2. En el engranaje, **Multijugador**:
   - El **Servidor de salas** ya viene puesto: `hunterhubid-gu-hub.duckdns.org`, un servidor de la comunidad que mantienen
     jugadores (no este proyecto). Déjalo como está.
   - Para jugar solo con tus amigos, uno de ustedes abre **Clave de emparejamiento** y elige **Generar una clave**. Crea una
     clave al azar de 32 letras y números en el dispositivo, sin preguntarle a ningún servidor, y la copia. Toca **Guardar**.
   - Comparte la clave: **Compartirla en el chat** la manda, con el servidor de salas, a un amigo en línea o a General o
     Global (mira [Chat y amigos](#chat-y-amigos)). O pégasela a tus amigos donde hablen.
   - Cada amigo toca **Usar esta clave** en esa línea del chat: queda guardada al momento. También puedes invitar desde el
     chat mismo: opciones del chat (el engranaje), **Invitar a tus salas**.
   - Todos necesitan el mismo servidor de salas y la misma clave.
3. En el juego, ve al pueblo, toca **ZL** y elige **Connect**. El anfitrión elige **Create Hub** y confirma con **X**; los
   demás eligen **Search Hubs** y eligen esa sala.
4. La primera vez que juegas en línea, un cartel dice a qué servidor se conecta el juego: como cualquier servidor de
   internet, ve tu dirección IP. Con mods o trucos activos, la primera vez que el juego llega al servidor de salas en cada
   sesión otro cartel los nombra (los demás cazadores ven lo que cambian) y puede apagar los trucos ahí mismo; nunca te
   impide jugar en línea (**Multijugador**, **Avisar de los mods**: Apagado, y no se muestra).
5. En la sala, publica una misión en el mostrador, o únete a una publicada ahí.

La app te ayuda en el camino: mientras no hayas estado en una sala, un aviso con estos pasos aparece cuando estás en el Hub
sin una, y la primera vez que entras a una sala un cartel corto dice qué hacer ahí.

Si no se ven las salas entre ustedes:

- Revisa que todos tengan el mismo **Servidor de salas** y la misma **Clave de emparejamiento**. **Pública** es sin clave:
  con una clave solo ves las salas con esa misma clave.
- **Comprobar servidor de salas**, en la misma página, dice si responde y cuántas salas muestra.
- Un anfitrión en PC tiene que permitir `MHGU.exe` en el Firewall de Windows: mira [Multijugador](#multijugador-1) de PC.
- Todos usan la misma versión de la app.

#### Juego local

Dos dispositivos en el mismo Wi-Fi pueden jugar juntos:

1. Los dos van al pueblo, tocan **ZL** y eligen **Connect**.
2. Uno (el anfitrión) elige **Create Hub** y confirma con **X**.
3. El otro elige **Search Hubs** y elige esa sala.
4. Si la sala no aparece: en el engranaje, **Multijugador**, **Red local**, **Buscar servidores**, escribe la IP del anfitrión y busca de nuevo.

Se probó crear la sala, encontrarla y entrar en un Motorola y una Anbernic, pero todavía no una misión completa.

#### Por internet

La app ya trae un servidor de salas puesto, `hunterhubid-gu-hub.duckdns.org`, que mantienen jugadores de la comunidad (no
este proyecto). Todos los que usan el mismo servidor encuentran las salas de los demás, sin abrir puertos.

1. Se juega como en [Juego local](#juego-local): uno crea la sala y los demás la buscan. Las salas de internet aparecen junto
   a las de tu Wi-Fi.
2. Para jugar solo con tus amigos: en el engranaje, **Multijugador**, todos ponen la misma **Clave de emparejamiento**. Solo
   los jugadores con esa clave ven sus salas. **Generar una clave** crea una, y el chat la comparte: mira
   [Jugar en línea, paso a paso](#jugar-en-línea-paso-a-paso).
3. **Servidor de salas** elige otro servidor: **Otro...** para escribirlo (un nombre o una IP, y `:puerto` si no es el 39510;
   el programa chico de la carpeta `server` aloja uno, ver `server/README.md`), o **Ninguno** para jugar solo en tu red local.
   **Comprobar servidor de salas** dice si responde y cuántas salas muestra.
4. Los servidores y las claves que escribes y guardas quedan en sus listas, el último primero (hasta 24), para elegirlos de
   nuevo; la **×** a su lado lo quita.

La primera vez que juegas en línea, un cartel dice a qué servidor se conecta el juego: como cualquier servidor de internet,
ve tu dirección IP.

Sin servidor: pon todos los dispositivos en la misma VPN (por ejemplo Tailscale o ZeroTier) y escribe la IP del anfitrión en esa VPN en **Buscar servidores**.

Los teléfonos y las PC con 0.1.6 o posterior se encuentran en las mismas salas, por el servidor o en la misma Wi-Fi. Probado
en 0.1.9: dos teléfonos en una sala por el servidor predeterminado con una clave de emparejamiento, y una PC entrando a la sala
de un teléfono por el servidor y en la misma Wi-Fi; todavía no una misión completa juntos.

#### Juego cruzado con emuladores

Los jugadores de esta app (teléfonos y PC) pueden jugar con jugadores de emuladores que corren el juego, en su juego en
línea. En el engranaje, **Multijugador**, **Jugar en línea con** (las filas de abajo quedan después en **Multijugador**,
**Jugar con emuladores**):

- **Salas de emuladores (Eden, Citron, Sudachi, yuzu)**: las salas multijugador de la familia de emuladores de yuzu.
  1. Elige una sala: **Salas públicas** lista las salas públicas donde se juega este juego (hasta 256 desde la 1.2; del lobby que usan esos
     emuladores, lo mantienen jugadores, no este proyecto), o escribe una en **Sala** (su dirección, y `:puerto` si no es
     24872), con su **Contraseña de la sala** si tiene. Elige un **Apodo** (de 4 a 20 letras, números, espacios, `.`, `_`, `-`).
  2. O **Crear la sala en este dispositivo**: los demás entran con la dirección que muestra el menú. En el mismo Wi-Fi no
     hace falta nada más; desde internet, redirige el puerto UDP 24872 (o el que elijas) a este dispositivo en el router.
  3. Guarda. Después juega como en el juego local: **Crear** y **Buscar campamentos** pasan por la sala, y los jugadores de
     emuladores que están en ella encuentran tu sala y tú las suyas. **Sala: estado** dice si estás dentro.
- **Ryujinx (LDN)**: los servidores LDN de Ryujinx (y Ryubing). Escribe el **Servidor de Ryujinx** que usan los jugadores de
  Ryujinx (no viene ninguno: lo eliges tú). Las reglas del servidor oficial de Ryujinx dicen que es solo para jugadores de
  Ryujinx y que otros programas pueden recibir allí una prohibición de su dirección IP; un servidor propio (el programa
  público ldn-server) sirve para los dos. A qué servidor entras es decisión tuya y responsabilidad tuya. Una **Frase de
  acceso** (`Ryujinx-` y 8 caracteres de `0-9`, `a-f`, como la crea Ryujinx) hace privadas tus salas.

Todos necesitan la versión 1.4.0 del juego. Un jugador con otra versión no puede entrar a tu sala, ni tú a la suya: la app
dice qué versión tiene, y el chat de la sala se lo explica. Con el juego cruzado el juego funciona como el original: la
sincronización de monstruos pequeños, los ajustes de vida de los monstruos y las misiones de la Aldea en la sala quedan
apagados. **Las salas de esta app** (lo predeterminado) deja todo como antes.

Probado en un PC: dos copias del juego se encontraron en una sala a través del servidor de salas de yuzu, y a través de un
sustituto del servidor de Ryujinx. Con los emuladores mismos y en teléfonos todavía no está probado.

#### Chat y amigos

La app tiene un chat propio, aparte del del juego: en el engranaje, **Multijugador**, **Chat** y **Amigos**. Tiene tres
chats, y mensajes privados con tus amigos:

- **Sala:** todos los de tu sala. Viaja por la conexión de la sala misma entre los juegos, así que no necesita relés de
  internet ni cartel. Solo lo ven los jugadores con una versión que tiene el chat, con el chat de la sala activo: los de un
  emulador no.
- **General:** todos los del chat en línea que juegan MHGU, en Android y PC.
- **Global:** todos los del chat en línea de los dos ports, MHGU y MH4U.

La página **Chat** se abre como una ventana de chat sobre el juego, más chica y que deja ver lo de atrás, solo con el
chat: su encabezado tiene una pestaña por cada chat que hay ahora (Sala, General, Global, Amigos), cada una con las líneas que
no leíste (en **Amigos** las flechas pasan de un amigo a otro), el engranaje abre las opciones del chat (los
interruptores, **Amigos**, las líneas sobre el juego, el botón del chat...) y la X la cierra; debajo, el texto para
escribir y **Enviar**, y las líneas, la más nueva primero, cada una sobre una tira oscura para que se lea sobre pasto o
nieve. Arrastra su parte de arriba para moverla y cualquiera de sus esquinas de abajo (cada una del tamaño de un pulgar) para agrandarla o achicarla; queda
donde la dejes (opciones del chat: **Ventana del chat a su lugar**). Mientras el teclado del teléfono está abierto, la
ventana sube arriba de todo de la pantalla y usa el alto que deja el teclado: el texto, **Enviar** y las últimas líneas
quedan a la vista. El botón del chat se mueve y se cambia de tamaño en **Personalizar controles y HUD**, como cualquier
botón, y queda guardado con el perfil de controles.

Jugando con el dedo, el juego sigue debajo de la ventana del chat y los controles táctiles funcionan alrededor: solo
los controles de la ventana toman el dedo, y tocar su parte vacía mueve la palanca o la cámara. Mientras escribes,
tocar fuera de la ventana la cierra junto con el teclado. Un menú del juego la esconde hasta que se cierra, el botón
de ajustes va al menú y el botón del chat la cierra. En las opciones del chat, **Fondo de la ventana**, **Fondo de
los mensajes** y **Fondo del campo de escribir** van de 0 a 100 %; el texto queda siempre sólido.
En PC la ventana del chat flota igual, con el mouse: un clic en sus controles es de la ventana, en cualquier otro lado
del juego; las teclas son del juego salvo mientras escribes en ella, y **F1** va al menú.

**Los dos chats empiezan apagados.** Hasta que actives uno, en la página **Chat** (debajo de las líneas), no se ve nada del chat sobre el
juego: **Chat de la sala** activa el de la sala (sin relés, nada sale de la sala) y **Chat en línea** Global, General y
amigos.

Un botón redondo del chat aparece sobre el juego mientras el chat en línea está activo, o el chat de la sala está activo y
estás en una sala. Un toque abre el chat, arrastrarlo lo mueve, y el número que tiene cuenta las líneas que no leíste. En **Chat**, **Opciones**, **Botón del
chat** lo apaga y **Tamaño del botón del chat** cambia su tamaño. Las líneas nuevas se ven 8 segundos a su lado, hasta cuatro, cada chat con su color y el nombre de cada jugador con el suyo
(las tuyas no; se van al abrirse un menú):
**Líneas sobre el juego** elige **Apagado**, **Sala y amigos** (lo predeterminado) o **Todos**.

**El chat en línea** (Global, General y amigos) está apagado hasta que lo activas con **Chat en línea**, en la página
**Chat**. La primera vez, una pregunta lo explica:

- Se conecta a relés públicos de Nostr: `relay.damus.io`, `nos.lol` y `relay.primal.net`, u otros que elijas en **Relés**.
  Como cualquier servidor de internet, ven tu dirección IP.
- Cualquiera puede leer Global y General: nunca compartas nada privado ahí. Los mensajes a un amigo se cifran en el
  dispositivo.
- Este proyecto no tiene servidores y no hay cuentas: eres una clave creada en el dispositivo, que se muestra como tu
  **código de amigo** (`XXXX-XXXX-XXXX`).
- No se guarda nada en ningún lado: las líneas no quedan guardadas, y el chat funciona solo mientras estás conectado.
- Tus amigos, silenciados, bloqueados y opciones del chat se guardan solo en el dispositivo, en `chat.txt`, junto a los
  ajustes. Desinstalar la app los borra y te da un código de amigo nuevo.

**Amigos:** en la página **Amigos**, **Tu código de amigo** muestra el tuyo (un toque lo copia). **Agregar un amigo** con su
código: se lo encuentra apenas los dos están en línea, y le llega una solicitud. Los mensajes privados funcionan cuando te
agrega también, al aceptarla en **Solicitudes**. La fila de un amigo dice si está en línea, en una sala, o cuándo se lo vio
por última vez. Un toque en ella ofrece **Hablar**, **Mandar mi clave de emparejamiento**, **Silenciar**, **Bloquear** y
**Quitar**.

**Silenciar y bloquear** los decide cada jugador: solo te afectan a ti, en tu dispositivo. **Silenciar** oculta las líneas de
alguien en los chats. **Bloquear** además corta sus mensajes privados, sus solicitudes y su estado en línea, y lo quita de
tus amigos. Usa **Alguien de este chat**, en la página del chat, o la fila del amigo. **Silenciados y bloqueados**, en
**Amigos**, lo deshace.

**Contra el spam:** puedes mandar una línea cada 4 segundos en Global y General (hasta 5 por minuto), y cada segundo en Sala
y con amigos; la misma línea dos veces en un minuto no se manda. Quien manda más de 6 líneas en 20 segundos queda silenciado
en tu dispositivo por 5 minutos. Una línea tiene hasta 200 caracteres.

#### Vida de los monstruos y misiones de aldea en sala

La vida de los monstruos ajustable (engranaje, **Juego**, **Vida de los monstruos**) y las misiones de aldea en sala (engranaje, **Multijugador**, **En la sala**) vienen de
MHGURecomp, el proyecto en el que se basa este. Todavía no se probaron a fondo en Android.

#### Jugar con jugadores de MHXX

Los jugadores de esta app pueden jugar con los del [port de MHXX](https://github.com/khorne-hub/xx-native) (Monster Hunter
XX 1.4, el juego del que viene MHGU, en teléfonos y PC) en las mismas salas:

1. En el engranaje, **Multijugador**: **Jugar en línea con** en **Las salas de esta app** (como viene) y **Jugar con
   jugadores de MHXX** activado. Guarda y vuelve a iniciar el juego. Los jugadores de MHXX activan **Jugar con jugadores de
   MHGU** en su **Multijugador** y también vuelven a iniciar.
2. En la misma Wi-Fi las salas se encuentran sin servidor de salas. Por internet todos necesitan el mismo servidor de
   salas, y tiene que alojar salas de juego cruzado. El servidor de salas predeterminado de la app solo lista las salas
   de MHGU, así que mientras **Servidor de salas** quede como viene, las salas de juego cruzado van en cambio por
   `meoli.viewdns.net`, otro servidor de la comunidad, que mantiene Klark231 (no este proyecto), que también es el
   predeterminado de la app de MHXX: no hay nada que poner. Un servidor que escribes en **Servidor de salas** (**Otro...**)
   también se usa para el juego cruzado, y tiene que ser el mismo en los dos juegos; si no aloja salas de juego cruzado,
   un aviso lo dice. Con **Servidor de salas** en **Ninguno: solo tu red local**, las salas quedan en la misma Wi-Fi. La
   **Clave de emparejamiento** no se usa para estas salas: MHXX no tiene.
3. Juega como en [Jugar en línea, paso a paso](#jugar-en-línea-paso-a-paso): uno crea la sala, los demás la buscan y entran.
   El anfitrión puede estar en cualquiera de los dos juegos. Un aviso dice cuándo entra un jugador de MHXX.
4. Misiones: el anfitrión publica una en el mostrador, los demás se unen en el **tablón de misiones** y eligen **Listo**
   en la puerta de salida, y el anfitrión sale último.
5. El chat (1.2): con **Chat de la sala** activado, su pestaña **Sala** habla con todos los de la sala cruzada, también
   los jugadores de MHXX (su pestaña **Sala**). El anfitrión pasa las líneas: con un anfitrión en la 1.1 o anterior no
   llegan.

Mientras está activado, estas salas van por el enlace de juego cruzado: quienes lo tienen apagado (y las versiones
anteriores de la app) no las ven, ni tú las suyas; apágalo para volver a jugar con ellos. El juego funciona como el
original: **Sincronizar monstruos pequeños**, los ajustes de vida de los monstruos y **Misiones de aldea en sala** quedan
apagados (en gris en el menú). Todos necesitan la versión 1.4.0 de MHGU, y los jugadores de MHXX la XX 1.4 (la XX 1.0 y
Generations no juegan con MHGU).

Probado en PC (MHGU y MHXX juntos, por un servidor y en la misma red sin servidor): salas, misiones de principio a fin
con tallado y recompensas, grupos de 3 y 4, jugadores que se van o cuyo juego se traba; y en teléfonos: MHGU en un
teléfono en la sala de MHXX de una PC (por un servidor y en la misma Wi-Fi), y MHXX en un teléfono en la sala de una PC.

### Dónde se guarda cada cosa

| Qué | Dónde |
|---|---|
| Ajustes, la posición de los controles táctiles y del HUD, el mapeo de mandos, el registro | `Android/data/com.mhgu.recomp/files`: `mhgurecomp.ini`, `touch_layout.txt`, `gamepad_mappings.txt`, `log.txt` (el de la sesión anterior: `log_prev.txt`) |
| Partidas | `Android/data/com.mhgu.recomp/files/MHGURecomp/save`, o la carpeta que elegiste en **Carpeta de partidas**. La partida que reemplaza una importación queda en `save_backups`, en `MHGURecomp` |
| Misiones de evento y descargas que importaste | `Android/data/com.mhgu.recomp/files/MHGURecomp/bonus` (la partida de la que vienen) |
| Trucos y mods que agregues | Las carpetas `cheats` y `mods` de tu carpeta del juego |

### Actualizar a una versión nueva

Desde la 1.2 la app oficial se actualiza sola: cuando sale una versión nueva, la muestra al arrancar con su tamaño y **Ver
cambios**, y **Actualizar** la descarga de Releases de esta página, la comprueba y la instala (engranaje, **Sistema**,
**Buscar ahora** mira en el momento). Android te pide confirmar la instalación, y la primera vez que permitas a la app
instalar apps ("Permitir de esta fuente", o "Confiar en esta fuente" en algunos teléfonos). Si Play Protect pregunta por
la app, toca **Más detalles** y después **Instalar sin analizar** (o **Instalar de todos modos**, según el teléfono), o
**Analizar app** si lo prefieres; si frenó la instalación, **Reintentar** en la pantalla de la app vuelve a preguntar sin
descargar nada. Antes de instalar se guarda una copia de tu partida en la carpeta de copias. A mano:

1. Descarga el APK nuevo desde [Releases](../../releases/latest) y ábrelo: se instala encima de la app que tienes. Tus
   partidas, ajustes, controles táctiles y carpeta del juego se mantienen.
2. Si la versión nueva necesita un código del juego nuevo, la app dice "Este libmhgugame.so es de otra versión" al arrancar.
   Haz de nuevo el paso 2 con la herramienta de la versión nueva (**Source code (zip)** en su versión de Releases) y copia
   los dos archivos nuevos a tu carpeta del dispositivo. De la 0.1.6 a la 0.1.9.2 el código del juego es el mismo.

### Pasarte a la app oficial

¿Bajaste la app de otra página (apkvision, por ejemplo)? Esa copia la firmó otra persona. Android solo instala una
actualización firmada igual que la app que tienes, así que el APK oficial no se instala encima. Android dice entonces "No
se instaló la app" o "el paquete entra en conflicto con un paquete existente". Haz esto una vez:

1. Guarda tu partida. En la app que tienes: engranaje, **Sistema**, **Tu partida**, **Exportar partida**, y elige una carpeta,
   como Descargas.
2. Abre los **Ajustes** del teléfono, **Aplicaciones**, **MHGU**, **Almacenamiento**, y toca **Borrar datos** (o **Borrar
   almacenamiento**).
3. Toca **Desinstalar**. Si Android pregunta si quieres conservar los datos de la app, di que no.
4. Instala el APK desde [Releases](../../releases/latest).
5. Ábrelo y elige tu carpeta del juego. Después engranaje, **Sistema**, **Tu partida**, **Importar partida**, y elige el archivo
   `system` de la carpeta del paso 1.

Tu carpeta del juego y el código del juego que creaste quedan como están. ¿Sigue diciendo "No se instaló la app"?

- Desinstalaste la copia vieja pero conservaste sus datos: instala de nuevo esa copia vieja y haz los pasos 2 y 3.
- La copia vieja puede estar también en otro espacio del teléfono (Segundo espacio, Apps duales, Carpeta segura o un
  perfil de trabajo): desinstálala también ahí.

El APK oficial está solo en las [Releases](../../releases/latest) de esta página: mira [Descargas oficiales](#descargas-oficiales).

### Desinstalar

- Exporta antes tu partida si quieres conservarla: mira [Exportar tu partida](#exportar-tu-partida).
- Desinstala la app como cualquier otra. Android puede ofrecerte conservar sus datos (tus partidas y ajustes); si no los
  conservas, se borran con la app.
- Tu carpeta del juego es tuya: guárdala para el juego de PC o bórrala. Los trucos y mods que agregaste están adentro.
- En la PC que usaste para la instalación, la herramienta guarda los compiladores que descargó en `.mhgu-tool`, en tu carpeta
  de usuario. Bórrala si no vas a crear el código del juego otra vez. Si faltaba el paquete lz4 de Python, la herramienta lo
  instaló (`pip uninstall lz4` lo quita); y Python queda, si lo instalaste para esto.

### Samsung: Game Booster

El panel de rendimiento de Samsung solo aparece en apps que reconoce como juegos, y un APK instalado a mano no cuenta. Para
tenerlo, instala el APK una vez desde una PC con [adb](https://developer.android.com/tools/adb):

```
adb install -r -i com.mhgu.recomp MHGU-0.1.7.apk
```

Usa el nombre del APK que descargaste. Es opcional: el juego corre igual sin esto. Para al menos verlo en Gaming Hub: **Mis juegos**, **Biblioteca**, los tres
puntos, **Añadir juegos**.

### Si algo falla

| Problema | Qué hacer |
|---|---|
| No sabes si tus archivos del juego están bien | Engranaje → **Sistema** → **Tu partida** → **Verificar archivos del juego**. Lee todos los archivos, dice qué está mal (falta, cortado, cambiado, otra versión, una copia modificada, el código del juego) y qué hacer; la lista completa va al registro. No cambia ni descarga nada |
| "No se instaló la app", o "el paquete entra en conflicto con un paquete existente" | Tienes una copia de la app bajada de otra página, firmada por otra persona. Guarda tu partida y sigue [Pasarte a la app oficial](#pasarte-a-la-app-oficial) |
| El instalador habla de "ABI", o dice que la app no es compatible | Este teléfono tiene un Android de 32 bits (por ejemplo Android Go). La app necesita uno de 64 bits, así que no se puede instalar en este teléfono |
| `python` no se reconoce | Instala Python de nuevo, marca **Add python.exe to PATH** y abre otra terminal |
| "Failed to build installable wheels" para lz4 | La herramienta desde la 0.1.9 lee el código del juego sin el paquete lz4 cuando tu Python no puede instalarlo: descárgala de nuevo |
| `FileNotFoundError` con `hle_symbols.txt`, o la herramienta no encuentra sus propios archivos | La herramienta se usó fuera de su descarga. Descomprime entero el **Source code (zip)** y usa `build_game.py` desde su carpeta `tools`, sin moverlo |
| `SyntaxError: invalid syntax` justo después de escribir `python build_game.py ...` | Se escribió dentro de la ventana de Python (IDLE, o la que tiene `>>>`). Ciérrala y escríbelo en la ventana negra que abre `cmd` (paso 4), o haz doble clic en `build_game.py` y arrastra tu carpeta a esa ventana |
| "there is no exefs/main" | La ruta debe ser la carpeta que contiene `exefs` y `romfs` |
| "Este exefs no es de la versión 1.4.0" | Usa el `exefs` con la actualización 1.4.0 |
| "romfs está incompleto" | Usa el `romfs` del juego base con la actualización aplicada. Tiene 35.531 archivos |
| "Falta libmhgugame.so" | Haz el paso 2 y copia los dos archivos nuevos a la carpeta de tu dispositivo |
| "Este libmhgugame.so es de otra versión" | El código del juego se creó con la herramienta de otra versión. Créalo de nuevo con la herramienta de la misma versión que tu APK (**Source code (zip)** en [Releases](../../releases/latest)). Después copia los dos archivos nuevos, `libmhgugame.so` y `libmhgugame.id`, a la carpeta de tu dispositivo |
| Zonas negras, partes que faltan, o se cierra, con archivos del juego que no sacaste tú | Los archivos del juego de otros lados suelen venir incompletos o dañados, y la app no puede arreglarlos. Arma la carpeta con tu propia copia, como dice el [paso 1](#paso-1-consigue-los-archivos-de-tu-juego), y cópiala de nuevo al dispositivo |
| La pantalla de archivos del juego dice "EACCES" u "open failed" | Otra app (un administrador de archivos, por ejemplo con Shizuku) creó la carpeta de la app en `Android/data`. Desde la 0.1.9 la app la recupera, o guarda sus archivos en su carpeta privada y lo avisa |
| El juego se cierra solo | Cierra otras apps y baja la Resolución 3D. Suele ser falta de memoria |
| Pantalla negra con solo los controles táctiles, o se cierra al presionar A | La copia de `romfs` a tu dispositivo no terminó. Cópiala de nuevo y revisa que ocupe 12,3 GB |
| El juego dice **Archivos del juego incompletos** | Algunos archivos de `romfs` se cortaron al copiarlos, y el juego puede cerrarse o verse en negro donde los lee. Copia `romfs` de nuevo y revisa que ocupe 12,3 GB |
| Se cierra después de unos minutos de juego | Actualiza a la 0.1.6 o una más nueva: usa la memoria de video de otra forma en GPU PowerVR. Si sigue pasando, comparte el registro: anota la memoria cada minuto |
| El juego tarda minutos en arrancar, con su carpeta en una tarjeta SD | El primer inicio lista despacio los archivos del juego ahí. Desde la 1.0.2 la lista se guarda y los inicios siguientes solo la revisan, y un cartel avisa cuando la carpeta está en una memoria lenta. Pasar la carpeta del juego a la memoria interna del teléfono arranca mucho más rápido |
| En un teléfono débil va lento | Activa el modo gama baja, apaga **Sombras** y prueba la resolución 3D al 33 % o al 25 %. Si sigue lento: modo gama baja, **Tostadora** |

Si sigue fallando, pregunta en el [Discord](https://discord.gg/sk5xEjEMwF) o abre un [issue](../../issues) con el modelo de tu dispositivo, la versión de la app y el registro. Si el juego se cierra por un error, aparece una pantalla para
compartirlo; si no, está en el engranaje, **Sistema**, **Tu partida**, **Compartir registro**. Si la pantalla se queda en negro y no llegas al
engranaje, mantén pulsado el ícono de la app: también ofrece **Compartir registro**. No adjuntes archivos del juego.

## PC (Windows)

La misma carpeta del juego sirve en una PC con Windows: `MHGU.exe` corre tu juego de forma nativa.

La descarga trae solo el programa: el código del juego (`mhgugame.dll` y `mhgugame.id`) se crea una vez a partir de tu propia
copia, con el propio programa: ábrelo, elige tu carpeta del juego y pulsa **Crear el código del juego en esta PC**
([paso 3 de la instalación](#paso-3-crea-el-código-del-juego)). La herramienta del código fuente también lo crea
[a mano](#crea-el-código-del-juego-a-mano).

### Qué ofrece

#### Teclado y mouse

- **Se juega solo con teclado y mouse:** WASD para moverte, el mouse gira la cámara, el clic izquierdo ataca (X) y F es el
  botón de acción (A): habla, abre, recoge y levanta objetos. La lista completa está en [Controles](#controles)
- **El clic derecho es un segundo ataque (A), solo con el arma desenfundada:** nunca habla con la gente, abre ni recoge por
  error
- **Todas las teclas se pueden cambiar,** hasta dos por botón, también los botones del mouse: **F1**, **Controles**,
  **Teclado y ratón**, **Asignación de teclas**. La cámara y tus botones combinados también pueden ir en teclas
- **Fijar al monstruo:** un toque de Alt (R3) deja la cámara fija en el monstruo, y aparece un candado junto al ícono del
  objetivo. Un disparo desde la postura normal apunta entonces al cuerpo del monstruo; tu propio apuntado, el fuego
  agachado y los movimientos de los estilos quedan en tus manos. Se puede desactivar: **F1**, **Controles**, **Fijar objetivo**
- **Escribe con tu teclado:** el nombre de tu personaje, y una línea de chat en una sala con **/**, también en una misión
- **Rueda de objetos** (1.2, con **Rueda de objetos** activada): mantén G y mueve el ratón hacia un objeto, y suelta G para
  elegirlo; la rueda del ratón cambia de página, y un clic derecho o Esc la cierran. **F1**, **Controles**, **Teclado y
  ratón** cambia la tecla
- **Una pantalla táctil:** en una PC con una, los controles táctiles del teléfono aparecen cuando la tocas (**Controles**,
  **Mostrar los controles táctiles**), y **Personalizar controles y HUD** los ubica

#### Menús y comodidad

- **El mouse en los menús del juego, como en los juegos nuevos:** en la caja de objetos, la bolsa, el menú de pausa, la caja
  de equipo y otras listas, y cuando alguien te habla o el juego te pregunta algo, apunta y haz clic. El clic izquierdo es A,
  el derecho es B, la rueda recorre las listas y pasa páginas, y los botones laterales pasan páginas. Mira
  [Controles](#controles)
- **WASD mueve el cursor en los menús del juego,** también en el pueblo: la caja de objetos, una tienda, el mostrador de
  misiones y su tablero
- **El menú de opciones (F1)** se usa con el mouse, el teclado o un mando, en español o en inglés. Esc, B o un clic afuera
  cierran cada ventana
- **Beber y comer más rápido:** los mismos dos trucos opcionales que en el teléfono, apagados, en **F1**, **Mods y trucos**, **Trucos**
- **Enviar todo a la caja:** como en el teléfono, apagado, en **F1**, **Juego**. Idea de Alfonso
- **Terminar la espera:** como en el teléfono, **ZL+ZR** mantenidos un segundo (los gatillos de un mando, o Tab y T en el
  teclado), en **F1**, **Juego**
- **Comodidades de los juegos más nuevos:** como en el teléfono, cada una apagada, en **F1**, **Juego**, **Comodidades**:
  **Moverse corta la pose**, **B cancela el afilado** y **Recompensas sin tiempo**
- **Tus propios trucos y mods:** mira [Trucos y mods](#trucos-y-mods-1)
- Importa tu partida desde un emulador o desde la app de Android, y expórtala para llevarla ahí: mira [Partidas](#partidas-1)
- El juego se detiene mientras su ventana está minimizada, y sigue donde estaba cuando la vuelves a abrir (**F1**,
  **Sistema**, **Pausar en segundo plano**)

#### Personalización

- **Mover el HUD:** **F1**, **Gráficos y audio**, **Pantalla y HUD**, **Mover el HUD**, y arrastra con el mouse cualquier parte: el reloj, la vida y la
  resistencia, el filo y los indicadores, el grupo, el mapa, la cámara de objetivo, la barra de objetos y las Artes de caza.
  La rueda cambia el tamaño de una parte, y **Ocultar** la saca de la pantalla. Es el mismo HUD con teclado y con mando. Cómo:
  mira [Controles](#controles)
- Una parte que moviste queda donde la pusiste: una línea de chat, un apuntado y el sello de Quest Complete ya no la
  devuelven, y no salta cuando se abre un menú del juego. Una parte que quedaría sobre la ventana de ese menú se oculta hasta
  que el menú se cierra
- **En una pantalla ancha,** **Posición del HUD** (**F1**, **Gráficos y audio**, **Pantalla y HUD**) acomoda el HUD en los 16:9 del medio, en 21:9, en
  32:9 o en todo el ancho
- **Botones combinados:** hasta 15 botones propios que aprietan varios a la vez, como A+X, cada perfil de controles con
  los suyos, en una tecla (**Asignación de teclas**) o en cualquier botón del mando (**Controles**, **Mando**,
  **Botones combinados**)

#### Pantalla y rendimiento

- La resolución de tu pantalla, en pantalla completa sin bordes por defecto, o en una ventana de cualquier tamaño. **F11** o
  **Alt+Enter** pasan de una a otra. La imagen toma la forma de la ventana al momento, desde 16:10 hasta ultra ancha
- Hasta 240 fps, o sin límite. Con cualquier cantidad de FPS el juego mantiene su velocidad normal
- **Resolución 3D** hasta el 25 %, con el HUD y el texto siempre nítidos
- **Modo gama baja** y **Tostadora** para gráficos integrados y PC débiles
- **FSR 3.1, XeSS-SR o FSR 4** para reconstruir una imagen 3D más chica; MSAA hasta 8x, FXAA y **Degradados suaves**
- **Filtro de escalado:** **Suave**, **Nítido (vecino más cercano)**, **FSR 1** o **SGSR 1**; **Viñeta** en **Color**
- **Sombras**, **Bloom**, **Profundidad de campo** y **Reverberación**: interruptores propios
- **Distancia de dibujado** para la gente de los pueblos y las salas, y **Campo de visión**
- **GPU:** en una PC con dos tarjetas gráficas, elige en cuál corre el juego (por defecto una dedicada si hay una)
- **Mostrar FPS y datos de la PC:** los FPS, la temperatura de la GPU, y con **Completo** el uso de la GPU y de la CPU
- El primer arranque prepara todos los shaders del juego mientras pasan los logos, para que menos cosas se vean negras la
  primera vez
- Con el juego en un disco rígido, el código del juego se lee por adelantado al arrancar, para que haya menos tirones

Más en [Gráficos y FPS](#gráficos-y-fps).

#### Con un mando

- Conéctalo y juega. **F1**, o **+** y **-** juntos, abren los ajustes
- El clic de la palanca derecha fija al monstruo
- **Cualquier mando:** si el juego no lee bien el tuyo, entra a **F1**, **Controles**, **Mando**, **Mapear un mando**, y aprieta cada
  botón una vez. Queda guardado para ese modelo
- El menú de opciones puede mostrar los botones con el estilo de tu mando (**Controles**, **Mando**, **Iconos del mando**)

#### Discord

Si la app de Discord está abierta en la misma PC, tu perfil muestra lo que estás haciendo: dónde estás, los monstruos que
cazas, el mapa y la zona, cuántos cazadores te acompañan, tu arma, y el nombre y el RC de tu cazador. Viene activado. Para
apagarlo: **F1**, **Multijugador**, **Discord**, **Presencia en Discord**. Para no mostrar tu nombre ni tu RC: **Mostrar nombre y RC del cazador**.
El juego solo habla con la app de Discord de tu PC.

### ¿Qué tan bien corre?

Medido en la PC del autor:

| PC | Dónde | Ajustes | FPS |
|---|---|---|---|
| Ryzen 5 3600XT, Radeon RX 6800 XT | Una cacería | 1600x900, sin límite | de 282 a 336 fps |
| La misma | El pueblo | Ventana de 1920x1080, sin límite, sincronización vertical apagada | unos 205 fps |
| La misma | Una misión | Imagen 3D a 3440x1440, límite de 240 fps | 240 fps, el límite |

Todavía no se midió en gráficos integrados ni en una PC débil. Si pruebas en una, un [issue](../../issues) con tu procesador,
tu tarjeta gráfica y los FPS ayuda.

### Qué necesitas

- **Windows 10 u 11** de 64 bits.
- **Una tarjeta gráfica con Vulkan 1.2** y su driver al día: los gráficos integrados de Intel desde los Core de 6.ª
  generación (2015), NVIDIA GeForce GTX 600 o más nueva, o AMD Radeon HD 7700, R7, R9 o más nueva.
- **Un procesador de 64 bits con SSE4.2:** Intel Core i3, i5, i7 (desde 2009) o más nuevos, AMD FX, serie A desde 2012, o
  Ryzen. Los más viejos no lo tienen, como un Intel Core 2 o un Atom de antes de 2013, un AMD Phenom II o Athlon II, o las
  series A y E de AMD de 2011, y el juego lo dice al arrancar.
- **8 GB de RAM** recomendados. Con 4 GB debería funcionar si no tienes nada más abierto, con cargas más lentas, pero no se probó.
- **Espacio libre:** unos 13 GB para tu carpeta del juego, unos 3 GB más mientras se crea el código del juego, y cerca de
  1 GB para el programa, sus shaders y las herramientas que crean el código del juego (se pueden borrar después).
- **Conexión a internet** la primera vez que se crea el código del juego: sus herramientas ocupan unos 90 MB.
- **Tu propia copia del juego,** actualizada a la versión 1.4.0.

### Instalación

Son tres pasos, y se hacen una sola vez.

#### Paso 1: Consigue los archivos de tu juego

Necesitas dos carpetas de tu propio juego: `exefs` y `romfs`. Deben incluir la actualización 1.4.0.

Si tu copia está en el emulador Ryujinx en tu PC:

1. Asegúrate de que el juego tenga aplicada la actualización 1.4.0.
2. Haz clic derecho en el juego, entra a **Extract Data** y extrae **ExeFS** y después **RomFS** en una carpeta vacía.

Deja las dos en una misma carpeta, por ejemplo `C:\MHGU`:

```
MHGU
├─ exefs
└─ romfs
```

Revísala: `romfs` tiene 35.531 archivos y ocupa unos 12,3 GB. Los archivos del juego sacados de otros lados suelen venir
incompletos o dañados. Usa los de tu propia copia. Cuando el juego abra, **F1** → **Sistema** → **Tu partida** →
**Verificar archivos del juego** lee todos los archivos (unos minutos) y te dice qué falta, qué está cortado, qué cambió o
es de otra versión.

Este proyecto no explica cómo volcar un juego de tu consola y no ofrece archivos del juego, keys ni enlaces a ellos.

#### Paso 2: Instala

No hay instalador: el programa es una carpeta.

1. Descarga `MHGU-PC-<versión>.zip` desde [Releases](../../releases/latest) y descomprímelo entero en una carpeta tuya, por
   ejemplo `C:\Juegos` (abierto desde dentro del zip, `MHGU.exe` no arranca). No en Archivos de programa: el juego guarda sus
   ajustes, cachés, registro y las herramientas que crean el código del juego en su propia carpeta, y Windows no lo deja
   escribir ahí. No le cambies el nombre a `MHGU.exe`: el código del juego busca el programa con ese nombre.
2. Abre `MHGU.exe`. Windows puede decir que no conoce el programa, porque no está firmado: **Más información**, **Ejecutar de
   todas formas**. Con el Control inteligente de aplicaciones activado, Windows lo bloquea: mira
   [Si algo falla](#si-algo-falla-1).
3. La primera vez, una pantalla te pide la carpeta del juego: **Elegir carpeta**, y selecciona tu carpeta `MHGU`. El juego la
   revisa y te dice exactamente qué falta si algo está mal. La carpeta queda recordada.

Si `MHGU.exe` está dentro de tu carpeta `MHGU`, junto a `exefs` y `romfs`, el juego la encuentra sin preguntar.

#### Paso 3: Crea el código del juego

El programa no trae código del juego, así que crea el tuyo a partir de tu propia copia, una vez, en tu PC. No se envía nada
a ningún lado.

Cuando tu carpeta tiene todo menos el código del juego, la pantalla dice que falta `mhgugame.dll`: pulsa **Crear el código
del juego en esta PC** y después **Crear**.

- La primera vez descarga sus herramientas, unos 90 MB: Python desde python.org y Zig, un compilador de C, desde PyPI, o
  desde ziglang.org, el sitio de Zig, si PyPI no responde. Los dos son software libre, se verifican con su SHA-256 antes
  de usarlos y nunca se descarga nada del juego.
- Necesita unos 3 GB libres en el disco donde está `MHGU.exe` mientras trabaja. Al terminar solo quedan las herramientas
  (unos 300 MB, en la carpeta `builder` junto a `MHGU.exe`), y **Borrar las herramientas** las quita también.
- Tarda de unos 5 a 30 minutos, según la PC, más la descarga la primera vez (unos 6 minutos en la PC del desarrollador,
  con un procesador de 6 núcleos). Usa todos los núcleos del procesador menos uno, con prioridad baja, así que puedes
  usar la PC mientras tanto.
- **Cancelar** lo detiene, y también cerrar la ventana o reiniciar la PC: lo que hizo se guarda, y **Seguir** continúa desde
  ahí. **Empezar de cero** olvida una creación a medias y empieza desde el principio.

Cuando diga que el código del juego está listo, tu carpeta tendrá dos archivos nuevos, y **Jugar** inicia el juego:

```
MHGU
├─ exefs
├─ romfs
├─ mhgugame.dll
└─ mhgugame.id
```

**Estos archivos salen de tu juego: guárdalos para ti y no los compartas.**

El primer arranque prepara los shaders del juego de fondo mientras pasan los logos; ocupan unos 340 MB en la carpeta `cache`.
Después un aviso dice que **F1** abre los ajustes. Para elegir otra carpeta después: **F1**, **Sistema**, **Tu partida**,
**Carpeta del juego**; el juego la usa desde el próximo arranque. Para volver a crear el código del juego: **F1**, **Sistema**,
**Código del juego**, **Crear el código del juego** (el juego se cierra y abre el creador).

El zip tiene una carpeta con los archivos del programa y nada del juego:

- `MHGU.exe`, y las bibliotecas que usa: `SDL3.dll`, `mhguffmpeg.dll` (los videos del juego) y `libxess.dll` (XeSS-SR)
- `gamelib_id.txt`: el id del código del juego que necesita esta versión. El `mhgugame.id` de tu carpeta tiene que decir lo mismo
- `builder_tools.zip`: las herramientas propias del proyecto que crean el código del juego (la primera creación las
  descomprime en `builder`)
- `pipelines.list`: estados gráficos que prepara el primer arranque
- `extras`: los trucos opcionales para beber y comer más rápido, que el primer arranque copia, apagados, a la carpeta `cheats`
  junto a `MHGU.exe`
- `licenses`: el aviso legal y las licencias, también en **F1**, **Créditos y licencias**, **Licencias**

<a name="paso-2-crea-el-código-del-juego-1"></a>
#### Crea el código del juego a mano

La otra forma, para una PC donde el programa no puede crearlo (sin internet, o una red que bloquea PyPI y también
ziglang.org): la herramienta del código fuente crea el mismo código del juego (el mismo id) con un Python tuyo.

1. Instala [Python](https://www.python.org/downloads/). Marca **Add python.exe to PATH** en el instalador.
2. Baja la herramienta de la misma versión que tu zip `MHGU-PC`: en [Releases](../../releases/latest), en **Assets**, haz
   clic en **Source code (zip)**.
3. Descomprímelo entero (clic derecho en el ZIP, **Extraer todo**). Abre la carpeta descomprimida y entra a `tools`. Deja
   `build_game.py` ahí: necesita las otras carpetas de la descarga a su lado.
4. Haz clic en la barra de direcciones de esa ventana, escribe `cmd` y presiona Enter.
5. Escribe esto, con tu propia carpeta, y presiona Enter:

   ```
   python build_game.py --pc C:\MHGU
   ```

   Esto va en la ventana negra que abrió `cmd` (el Símbolo del sistema), no dentro de la ventana de Python (IDLE, o una
   que dice Python 3.x con `>>>`): ahí solo contesta `SyntaxError`. Sin escribir nada: haz doble clic en `build_game.py`,
   arrastra la carpeta del juego a la ventana que se abre y presiona Enter.

La primera vez descarga llvm-mingw, el compilador del juego de PC (unos 150 MB). Después trabaja solo: unos 10 minutos en una
PC rápida, y hasta una hora en una de 2 núcleos. Cuando diga **Done**, tu carpeta tendrá los mismos dos archivos nuevos
(`mhgugame.dll` y `mhgugame.id`), y `MHGU.exe` arranca el juego con ellos.

¿También juegas en Android? Quita `--pc`: una sola corrida crea el código del juego para los dos, y agrega además
`libmhgugame.so` y `libmhgugame.id`. Entonces también descarga el compilador de Android de Google (unos 1,8 GB). Si ya habías
creado los del teléfono, al hacerlo de nuevo conserva esos y solo agrega los de PC.

### Controles

- **Teclado y mouse:** WASD para moverte (en los menús del juego, como la caja de objetos, una tienda o el mostrador de
  misiones, mueve el cursor), Shift izquierdo corre (R), Ctrl izquierdo camina. Clic izquierdo o R es X, F es A (hablar,
  abrir, recoger, levantar objetos, confirmar), el clic derecho también es A pero solo con el arma desenfundada (un ataque:
  nunca habla, abre ni recoge), Espacio B, E o el botón del medio Y (envainar, usar un objeto), Q es L, Tab y T son ZL y ZR,
  Enter es +, Retroceso −, las flechas son la cruceta, M el minimapa (L3), un toque de Alt el bloqueo en el monstruo (R3) e
  I, J, K, L giran la cámara. La rueda del mouse gira la barra de objetos. Haz clic en la ventana para girar la cámara con el
  mouse; Esc suelta el mouse. Todas las teclas se pueden cambiar: **F1**, **Controles**, **Teclado y ratón**, **Asignación de
  teclas**.
- **El mouse en los menús del juego:** en la caja de objetos, la bolsa, el menú de pausa, la caja de equipo y otras listas,
  y cuando alguien te habla o el juego te pregunta algo, aparece el puntero y funciona como en los juegos nuevos: apunta a
  una fila o a una casilla para elegirla (se ven sus datos), el clic izquierdo es A (confirma lo que apuntas, o lo elegido,
  y sigue la conversación), el clic derecho es B (vuelve; en los menús y las conversaciones no es A, F sí), la rueda recorre
  las listas y pasa las páginas de la caja (en una cantidad suma o resta uno, en una pregunta de sí o no elige la respuesta,
  que en casi todas también puedes apuntar y hacer clic; en las demás confirma con F), y los botones laterales pasan las
  páginas. Fuera de los menús y las conversaciones el mouse gira la cámara como antes. En esos menús y conversaciones el
  clic izquierdo es A, no X: donde un menú pida X, presiona R. Para apagarlo: **F1**, **Controles**, **Teclado y ratón**,
  **Ratón en los menús del juego**.
- **Mando:** conéctalo y juega; + y − juntos abren los ajustes. Si el juego no lee bien el tuyo: **Controles**, **Mando**,
  **Mapear un mando**.
- **F1** abre los ajustes, **F11** o **Alt+Enter** pasan de pantalla completa a ventana, **F12** guarda una captura en `shots`,
  **F7** prueba los niveles de MSAA sin guardarlos, y **/** abre el chat en un hub (en un teclado en español es la tecla **-**;
  se puede cambiar en **Asignación de teclas**).
- **El HUD:** abre **F1**, **Gráficos y audio**, **Pantalla y HUD**, **Mover el HUD** y arrastra con el mouse cualquier parte: el reloj, la vida y la
  resistencia, el filo y los indicadores, el grupo, el mapa, la cámara de objetivo, la barra de objetos y las Artes de caza.
  La rueda sobre una (o **-** / **+**) cambia su tamaño, **Ocultar** la saca de la pantalla, **Restablecer** devuelve la
  elegida a su lugar y **Por defecto** todas. Fuera de una cacería, unos marcos muestran dónde va cada parte. **Guardar** lo
  conserva; Esc cancela.

### Gráficos y FPS

En una portátil con gráficos integrados, o en una pantalla 4K, baja la **Resolución 3D** en **F1**, **Gráficos y audio** (el HUD y el
texto siguen nítidos), o activa el **Modo gama baja** en **Gráficos y audio**: la imagen 3D queda en unas 720 líneas (66 % en
1080p, 50 % en 1440p, 33 % en 4K) y se apagan el bloom, el desenfoque de profundidad, el MSAA y el FSR. Su tercera opción,
**Tostadora**, baja a unas 540 líneas, 30 fps y sin sombras ni FXAA. Los dos cambios se aplican al reiniciar el juego. La
resolución 3D acepta cualquier porcentaje del 10 % al 200 % (izquierda y derecha la cambian de a uno, un clic ofrece los
habituales; por encima de 100 % se dibuja más grande y se achica, bajo tu responsabilidad); **Resolución de
renderizado**, **Personalizada**, fija un tamaño exacto. **Filtro de escalado** ofrece también **FSR 1**, y la página
**Color** sus tres presets, como en el teléfono.

**Efectos**, en **Gráficos y audio**, omite los efectos de partículas del juego (golpes, chispas, fuego, alientos, polvo,
lluvia): más rápido donde hay muchos, pero también desaparecen los efectos que avisan del ataque de un monstruo. **Borrar la
caché de shaders**, en su página **Avanzado**, hace que el próximo inicio vuelva a armar todos los shaders, para una imagen que muestra algo
mal después de actualizar el driver de la GPU; mientras se arman, un cartel chico dice cuánto falta.

**Límite de FPS**, en **Gráficos y audio**, va de 15 a 240, o **Sin límite** (60 por defecto). Sin límite necesita la
**Sincronización vertical** apagada: con ella encendida, el máximo es la frecuencia del monitor. En una PC que no sostiene 60,
30 es más parejo. En **Pantalla y HUD** está **Mostrar FPS y datos de la PC**: **Básico** muestra los FPS, el tiempo por cuadro, el
cuadro más largo y la temperatura de la GPU, y **Completo** agrega una línea de la GPU (uso, frecuencia, memoria de video) y
otra de la CPU. Windows no deja que un programa lea la temperatura de la CPU.

Con **FSR** activado, la fila **Escalador** (**Imagen y sonido**) también ofrece XeSS-SR. Necesita gráficos Intel Iris Xe o Arc, o
una tarjeta con DP4a como una AMD RX 6000 o una NVIDIA RTX 3000 o más nueva (donde cuesta más que FSR 3.1), y el Microsoft
Visual C++ Redistributable (x64). Sin eso el juego usa FSR 3.1, y la fila dice por qué. **FSR 4**, también en esa lista, es
para las AMD Radeon RX 9000: no se probó y necesita el archivo `amd_fidelityfx_vk.dll` de la propia AMD al lado de `MHGU.exe`,
que no viene incluido. Consíguelo solo de AMD, nunca de otro sitio. Sin él se usa FSR 3.1. FSR tiene su propio costo: para
ganar velocidad en una GPU débil, mejor baja la resolución 3D o usa el modo gama baja.

En **Gráficos y audio**, **Pantalla y HUD**: **Modo de ventana** (Sin bordes, Pantalla completa o Ventana), **Resolución de pantalla**, **Campo de
visión**, **Posición del HUD** para pantallas anchas, y **Llenar la pantalla**, que hace que los videos del juego y los fondos
de los menús llenen una pantalla más ancha que 16:9 en lugar de mostrar barras a los costados. En **Gráficos y audio**:
**Sombras** y el volumen; en su **Imagen y sonido**: **MSAA**, **FXAA**, **Distancia de dibujado**, **Bloom**,
**Profundidad de campo**, **Degradados suaves**, **Reverberación** y **Silenciar en segundo plano**; en su
**Avanzado**: **GPU**.

### Partidas

Desde **F1**, **Sistema**, **Tu partida**:

- **Carpeta de partidas** (1.2): como en Android, tu partida en una carpeta que elijas, o **Usar khorne-ports
  (sincronizar)**: `khorne-ports\MHGU` en la carpeta que ya usan los otros ports de esta PC, o en Mi unidad de Google
  Drive para PC, OneDrive, Dropbox o una carpeta que elijas; antes se copia, se comprueba y se respalda la partida. Con
  Google Drive para PC, deja khorne-ports disponible sin conexión (en el Explorador, clic derecho en la carpeta,
  **Disponible sin conexión**). **Sincronizar entre dispositivos** lo explica paso a paso
- **Importar partida:** elige el archivo `system` de una partida. De Ryujinx: clic derecho en el juego, **Open User Save
  Directory**; de yuzu: clic derecho en el juego, **Open Save Data Location**; del teléfono: expórtala ahí (mira
  [Pasar una partida entre Android y PC](#pasar-una-partida-entre-android-y-pc)). Se reemplazan los personajes de acá, el
  juego se reinicia con ella, y la partida que reemplaza queda en `%APPDATA%\MHGURecomp\save_backups`.
- **Exportar partida:** primero guarda en el juego, después elige una carpeta, y ahí se crea una carpeta `MHGU_save_...` con
  `system` y `system_backup`. Para llevarla a un emulador, guarda una copia de lo que haya en su carpeta de partidas y copia
  los dos archivos. Para llevarla al teléfono, copia `system` y usa **Importar partida** ahí.
- **Misiones de evento y descargas:** pon el archivo `system` de una partida que las tenga (la tuya, de un emulador o de una
  copia de tu consola) en una carpeta llamada `bonus` junto a `MHGU.exe`. En su próximo arranque el juego copia sus descargas
  a tu partida, solo si tu partida todavía no tiene ninguna propia (con **Contenido extra** activado, como viene). Exporta tu
  partida antes para tener una copia. El juego no incluye ninguna: las traes tú, bajo tu responsabilidad.

### Trucos y mods

- **Trucos:** archivos `.txt` en el formato de Atmosphere, para la versión 1.4.0 (su id de compilación es
  `FB08F1D20FD1204F`). **F1**, **Mods y trucos**, **Trucos**, **Agregar trucos**, y elige los archivos. Entran apagados: activa cada uno en esa
  página y pulsa **Guardar**. Activarlos o desactivarlos no necesita reiniciar.
- **Mods:** la carpeta de un mod con `romfs` o `exefs` adentro, o un `.zip` de esa carpeta. **F1**, **Mods y trucos**, **Mods**,
  **Agregar un mod**. Después se ordenan y se activan en esa página: cuando dos cambian el mismo archivo, gana el que está más abajo en la
  lista.
- Van a las carpetas `cheats` y `mods` de tu carpeta del juego, donde también puedes ponerlos tú, y el juego se reinicia para
  leerlos. Cada archivo de trucos y cada mod tiene su **Quitar**: los trucos de un archivo dejan de funcionar al momento, y un
  mod que el juego está usando se va al reiniciar.
- Los trucos opcionales para beber y comer más rápido también están, apagados.
- Los trucos y mods que cambian el código del juego funcionan, pero esa parte del juego corre más lenta. En línea, usa
  trucos solo si todos en la sala están de acuerdo.

### Multijugador

El juego local y las salas por internet funcionan como en el teléfono, con el mismo código y las mismas opciones, en **F1**,
**Multijugador**: mira [Jugar en línea, paso a paso](#jugar-en-línea-paso-a-paso), [Juego local](#juego-local),
[Por internet](#por-internet), [Juego cruzado con emuladores](#juego-cruzado-con-emuladores) y
[Jugar con jugadores de MHXX](#jugar-con-jugadores-de-mhxx). En el pueblo, presiona
ZL (Tab) y elige **Connect**.

- **Create Hub** se confirma con X: R en el teclado.
- La primera vez que creas una sala, el Firewall de Windows pregunta si MHGU puede usar la red. Permítelo, o nadie podrá
  encontrar tu sala ni entrar. Solo lo necesita el anfitrión. Si dijiste que no: Seguridad de Windows, **Firewall y protección
  de red**, **Permitir una aplicación a través del firewall**.
- La búsqueda pregunta en todas las redes de la PC. Por una VPN, como Tailscale o ZeroTier, también puedes escribir la IP del
  anfitrión en **Buscar servidores** y reiniciar el juego.
- Una PC y un teléfono juegan en la misma sala (0.1.6 o posterior en los dos).
- **Chat y amigos:** el mismo chat que en el teléfono, en **F1**, **Multijugador**, **Chat**: mira
  [Chat y amigos](#chat-y-amigos). En PC no hay botón del chat; las líneas nuevas igual se ven unos segundos sobre el juego
  (**Líneas sobre el juego**).
- La vida de los monstruos ajustable (**Juego**, **Vida de los monstruos**, con la vida de misiones concretas en **Ajustes por misión**) y las misiones
  de aldea en sala (**Multijugador**, **En la sala**) vienen de MHGURecomp.

Probado en PC: entrar a la sala de un teléfono por el servidor de salas y en la misma Wi-Fi. Todavía no: crear una sala en la
PC (necesita el permiso del firewall) y una misión completa.

### Dónde se guarda cada cosa

| Qué | Dónde |
|---|---|
| Ajustes, la carpeta que elegiste, el mapeo de mandos, la posición del HUD | Junto a `MHGU.exe`: `mhgurecomp.ini` (y el del propio menú de ajustes, `forge_imgui.ini`), `game_folder.txt`, `gamepad_mappings.txt`, `touch_layout.txt` |
| Cachés de shaders, capturas, el registro | Junto a `MHGU.exe`: `cache`, `shots`, `log.txt` (el de la sesión anterior: `log_prev.txt`) |
| Las herramientas que crean el código del juego, y su registro | Junto a `MHGU.exe`: `builder` (Python y Zig; mientras crea, también su carpeta de trabajo), `builder_log.txt` |
| Los trucos incluidos, y qué trucos están apagados | Junto a `MHGU.exe`: `cheats` |
| Partidas | `%APPDATA%\MHGURecomp\save`. Una partida que importas espera en `save_import`, junto a `MHGU.exe`, hasta que el juego se reinicia, y la partida que reemplaza queda en `save_backups`, en `%APPDATA%\MHGURecomp` |
| Trucos y mods que agregues | Las carpetas `cheats` y `mods` de tu carpeta del juego |

Para abrir `%APPDATA%`, escríbelo en la barra de direcciones del Explorador de archivos y presiona Enter.

### Actualizar a una versión nueva

Desde la 1.2 la versión de PC también se actualiza sola: la tarjeta de la versión nueva al arrancar, o **F1**, **Sistema**,
**Buscar ahora**. **Actualizar** descarga su zip de Releases de esta página y comprueba su SHA-256; después el juego se
cierra, `MHGU-updater.exe` pone los archivos nuevos (nunca tus partidas, ajustes, mods ni `mhgugame.dll`; si algo falla,
deja todo como estaba) y el juego se vuelve a abrir. A mano:

1. Descomprime la versión nueva y copia sus archivos encima de los viejos. Tus ajustes, la carpeta que elegiste y la posición
   del HUD se mantienen, y tus partidas quedan como estaban en cualquier caso.
2. Si la versión nueva necesita un código del juego nuevo, el juego dice "Este mhgugame.dll es de otra versión" al arrancar:
   pulsa **Crear el código del juego en esta PC** y después **Crear** (las herramientas ya están). A mano: la herramienta de
   la versión nueva, como en [Crea el código del juego a mano](#crea-el-código-del-juego-a-mano).

### Desinstalar

- Borra la carpeta del programa, la que tiene `MHGU.exe`. Sus ajustes, cachés, capturas, registro, trucos incluidos y las
  herramientas del creador del código del juego (`builder`) se van con ella.
- Tus partidas quedan en `%APPDATA%\MHGURecomp`. Borra también esa carpeta solo si quieres perderlas, y guarda una copia antes.
- Tu carpeta del juego es tuya: guárdala para el teléfono o bórrala. Los trucos y mods que agregaste están adentro.
- Si creaste el código del juego a mano, la herramienta guarda los compiladores que descargó en `.mhgu-tool`, en tu carpeta
  de usuario. Bórrala si no vas a crear el código del juego otra vez. Si faltaba el paquete lz4 de Python, la herramienta lo instaló (`pip uninstall lz4` lo quita); y
  Python queda, si lo instalaste para esto.
- No se instala nada más: no hubo instalador, y el juego no guarda ajustes en el Registro de Windows. Si permitiste MHGU en
  el Firewall de Windows, esa regla queda hasta que la quites en Seguridad de Windows.

### Si algo falla

| Problema | Qué hacer |
|---|---|
| No sabes si tus archivos del juego están bien | **F1** → **Sistema** → **Tu partida** → **Verificar archivos del juego**. Lee todos los archivos, dice qué está mal y qué hacer; la lista completa va a `log.txt`. No cambia ni descarga nada |
| `python` no se reconoce | Instala Python de nuevo, marca **Add python.exe to PATH** y abre otra terminal |
| `FileNotFoundError` con `hle_symbols.txt`, o la herramienta no encuentra sus propios archivos | La herramienta se usó fuera de su descarga. Descomprime entero el **Source code (zip)** y usa `build_game.py` desde su carpeta `tools`, sin moverlo |
| `SyntaxError: invalid syntax` justo después de escribir `python build_game.py ...` | Se escribió dentro de la ventana de Python (IDLE, o la que tiene `>>>`). Ciérrala y escríbelo en la ventana negra que abre `cmd` (paso 4), o haz doble clic en `build_game.py` y arrastra tu carpeta a esa ventana |
| "there is no exefs/main" | La ruta debe ser la carpeta que contiene `exefs` y `romfs` |
| "Este exefs no es de la versión 1.4.0" | Usa el `exefs` con la actualización 1.4.0 |
| "romfs está incompleto" | Usa el `romfs` del juego base con la actualización aplicada. Tiene 35.531 archivos |
| Zonas negras, partes que faltan, o se cierra, con archivos del juego que no sacaste tú | Los archivos del juego de otros lados suelen venir incompletos o dañados, y el juego no puede arreglarlos. Arma la carpeta con tu propia copia, como dice el [paso 1](#paso-1-consigue-los-archivos-de-tu-juego-1) |
| "no se encontró SDL3.dll" | Descomprime primero el zip entero en una carpeta: `MHGU.exe` no arranca desde dentro del zip |
| El Control inteligente de aplicaciones lo bloqueó | Bloquea los programas sin firma, sin **Ejecutar de todas formas**, y `MHGU.exe` no está firmado: solo arranca con el Control inteligente de aplicaciones desactivado (Seguridad de Windows, **Control de aplicaciones y navegador**, **Configuración de Control inteligente de aplicaciones**). Piénsalo antes: en muchas versiones de Windows no se puede volver a activar sin reinstalar Windows |
| "En esa carpeta falta mhgugame.dll" | La descarga no lo trae: pulsa **Crear el código del juego en esta PC** en esa pantalla ([paso 3 de la instalación](#paso-3-crea-el-código-del-juego)) |
| "Este mhgugame.dll es de otra versión" | Se creó para otra versión: pulsa **Crear el código del juego en esta PC** en esa pantalla y se vuelve a crear para esta |
| El creador no puede descargar sus herramientas | Revisa la conexión a internet y pulsa **Seguir**: la descarga continúa desde donde quedó. Si PyPI (`files.pythonhosted.org`) no responde, porque algunos proveedores de internet o filtros lo bloquean, el creador descarga Zig de ziglang.org, el sitio de Zig, por su cuenta. Si los dos están bloqueados, lo dice: otra red, u otro DNS como 1.1.1.1, lo evita; o crea el código del juego [a mano](#crea-el-código-del-juego-a-mano) |
| Tu antivirus avisa, bloquea o borra `zig.exe` o `python.exe` de la carpeta `builder` | Son el Zig y el Python oficiales, verificados con su SHA-256 antes de usarlos; algunos antivirus desconfían de un compilador recién descargado. Permite la carpeta `builder` junto a `MHGU.exe` y pulsa **Seguir**, o crea el código del juego [a mano](#crea-el-código-del-juego-a-mano) |
| El creador dice que no hay espacio suficiente | Necesita unos 3 GB libres en el disco donde está `MHGU.exe` mientras trabaja. Libera espacio, o mueve la carpeta del programa a otro disco, y pulsa **Seguir** |
| El creador se detuvo y **Seguir** vuelve a fallar | **Empezar de cero** borra lo que hizo y empieza desde el principio. Si sigue fallando, adjunta `builder_log.txt` (junto a `MHGU.exe`) a un [issue](../../issues) |
| "A este procesador le faltan instrucciones que necesita el código del juego" | El juego de PC necesita un procesador con SSE4.2: mira [Qué necesitas](#qué-necesitas-1) |
| "Este programa tiene que llamarse MHGU.exe" | Vuelve a ponerle `MHGU.exe` |
| "La tarjeta gráfica de esta PC no tiene controlador Vulkan" | Instala el último driver desde el sitio del fabricante de tu tarjeta. Las más viejas no tienen: mira [Qué necesitas](#qué-necesitas-1) |
| "Windows se quedó sin memoria" | Cierra otros programas o deja que Windows administre el archivo de paginación |
| Pide la carpeta del juego en cada arranque | Windows no lo deja escribir en su carpeta: sácalo de Archivos de programa |
| Se cierra al arrancar, o la ventana queda negra | Actualiza el driver de tu tarjeta gráfica |
| El mouse no gira la cámara | Haz clic primero en la ventana. Esc suelta el mouse |
| La fila **Escalador** dice que se usa FSR 3.1 | El escalador que elegiste no puede correr en esta PC, y la ayuda de la fila dice por qué. Para XeSS-SR suele faltar el Microsoft Visual C++ Redistributable (x64) |
| Va lento | Baja la **Resolución 3D** o activa el **Modo gama baja**; si sigue lento, **Tostadora**. En una portátil con dos tarjetas gráficas, revisa que **GPU** muestre la dedicada |

El registro está en **F1**, **Sistema**, **Tu partida**, **Carpeta del registro** (`log.txt`; si el juego se cerró y lo volviste a
abrir, el de esa sesión es `log_prev.txt`): adjúntalo a un [issue](../../issues) con el procesador y la tarjeta gráfica de tu
PC. No adjuntes archivos del juego. También puedes preguntar en el [Discord](https://discord.gg/sk5xEjEMwF).

## Legal

Este proyecto no está afiliado, respaldado ni patrocinado por la Gran C ni la Gran N. Monster Hunter es una marca de la Gran C.
Switch es una marca de la Gran N.

Este repositorio y sus lanzamientos no contienen código del juego, datos del juego, ROMs ni keys. Úsalo solo con una copia del
juego que te pertenezca. Los pedidos de archivos del juego, keys o `libmhgugame.so` o `mhgugame.dll` ya hechos se cerrarán.

Titulares de derechos: abran un issue para ponerse en contacto.

## Créditos

Basado en el proyecto de código abierto MHGURecomp (licencia MIT) y las bibliotecas listadas en
[THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES). Sus licencias, con el aviso legal, también están en la app: engranaje, **Créditos y licencias**, **Licencias**. En PC: **F1**, **Créditos y licencias**, **Licencias**, y la carpeta `licenses` junto a `MHGU.exe`.

Aportaron al desarrollo:

- tabarong
- Klark231
- Alfonso Matador
- popzol
- BlitzWOLF

Servidor de salas predeterminado para jugar con jugadores de MHXX: meoli.viewdns.net, de Klark231.

El port para iOS: Moka Illustra ([mokaillustra](https://github.com/mokaillustra)), [mhgu-recomp-ios](https://github.com/mokaillustra/mhgu-recomp-ios), con la autorización de KHORNE.

Del mismo autor, recompilados de la misma forma para Android y PC: [MH4U](https://github.com/khorne-hub/4u-native)
(Monster Hunter 4 Ultimate), [MH3U](https://github.com/khorne-hub/3u-native) (Monster Hunter 3 Ultimate) y
[MHXX + Generations](https://github.com/khorne-hub/xx-native) (Monster Hunter XX y Monster Hunter Generations).

El creador de la app, que crea el código del juego en el teléfono, la primera vez descarga Python
([python.org](https://www.python.org), licencia PSF) y [Zig](https://ziglang.org) (MIT; con LLVM, Apache 2.0 con excepciones
de LLVM); sus licencias también están en **Licencias** de la app.

## Descargas oficiales

MHGU para Android es gratis, igual que su versión de PC. Las únicas descargas oficiales son los links que da khorne-hub,
empezando por las [Releases](https://github.com/khorne-hub/gu-native/releases) de este repositorio. Si la bajaste de otro
lado, pagaste por ella o tu copia vino con publicidad, no es la oficial. En la app, el botón de GitHub arriba en el menú de
opciones, junto a **Guardar**, abre esta página en tu navegador, y el botón de Discord a su lado el [Discord](https://discord.gg/sk5xEjEMwF) de la comunidad.

Todos los APK oficiales están firmados con la misma clave. La huella SHA-256 de su certificado es:

```
D7:2F:6F:F1:55:E0:31:2C:9C:74:86:C5:30:64:60:38:E4:24:94:C0:AD:7C:D6:5F:4B:19:FF:5D:0F:32:B2:97
```

Para revisar un APK: `apksigner verify --print-certs MHGU-<versión>.apk` (build-tools del SDK de Android). Una copia firmada
con otra clave tampoco se puede instalar encima de la app oficial. Desde la 0.1.9 la app también lo revisa: una copia
firmada con otra clave lo avisa una vez al arrancar.

La app también te avisa cuando sale una versión nueva. Como mucho una vez al día le pregunta a GitHub cuál es la última
versión de este repositorio (no se envía nada más, ni siquiera el modelo del teléfono), y al abrir el juego te avisa. Nunca
descarga ni instala nada sin ti. Engranaje, **Sistema**, **Buscar actualizaciones** lo apaga. Desde la 1.2 la app oficial, y
solo ella (firmada con esta clave), se actualiza sola: el APK sale solo de Releases de este repositorio, y antes de
instalarlo comprueba su SHA-256 con el de la versión, su certificado (la huella de arriba), que sea esta misma app y que sea
más nueva. Una copia firmada con otra clave sigue con el aviso que abre la página de la versión.

La versión de PC no tiene esa firma: cada versión publica el SHA-256 de su zip. Para revisar el tuyo en Windows, abre una
terminal en su carpeta y ejecuta `certutil -hashfile <archivo> SHA256`; el resultado tiene que coincidir con el de la versión.

## Licencia

Desde la versión 0.1.7, MHGU para Android y MHGU para PC tienen la [licencia](LICENSE) propia del proyecto (en inglés): puedes
descargar el APK y el zip de PC de esta página, instalarlos en tus dispositivos, leer el código y compilarlo para ti, pero para
redistribuir la app o su código en cualquier otro lugar, con cualquier nombre, hace falta mi permiso por escrito antes (abre un
issue para pedirlo). Las versiones 0.1.6 y anteriores siguen con la licencia MIT con la que se publicaron, y las partes de
terceros conservan sus propias licencias. FFmpeg, que reproduce los videos del juego, tiene la licencia GNU LGPL 2.1: cada versión
desde la 0.1.7 trae su código fuente, y puedes modificar MHGU para tu propio uso y aplicarle ingeniería inversa para depurar esos
cambios.

## Para desarrolladores

El runtime se compila con `native/build_native.sh` (el `libmain.so` de Android) y `native/build_windows.sh` (`MHGU.exe`), la app
con Gradle en `android/`, y la librería del juego de cada jugador con `tools/build_game.py`.
