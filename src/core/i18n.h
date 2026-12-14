// Textos do jogo em português, inglês e espanhol.
#pragma once
#include <string>

enum Lang { PT, EN, ES, LANG_COUNT };

#define STRINGS(X) \
 X(TITLE, "TRILHOS DO ACASO", "RAILS OF CHANCE", "VÍAS DEL AZAR") \
 X(LANG_NAME, "Português", "English", "Español") \
 X(DRIVER, "Maquinista: %s", "Engineer: %s", "Maquinista: %s") \
 X(REGION, "Região: %s  -  %s", "Region: %s  -  %s", "Región: %s  -  %s") \
 X(TRAIN, "Trem deste turno: até %d km/h, motor %d%%, freios %d%%", "Today's train: up to %d km/h, engine %d%%, brakes %d%%", "Tren de este turno: hasta %d km/h, motor %d%%, frenos %d%%") \
 X(PICK, "W/S ou 1-4: modo     L: idioma     ESC: menu e comandos", "W/S or 1-4: mode     L: language     ESC: menu and controls", "W/S o 1-4: modo     L: idioma     ESC: menú y controles") \
 X(START, "ENTER para começar", "Press ENTER to start", "ENTER para empezar") \
 X(DIFF0, "Fácil", "Easy", "Fácil") X(DIFF1, "Médio", "Medium", "Medio") X(DIFF2, "Difícil", "Hard", "Difícil") X(DIFF3, "Hardcore", "Hardcore", "Hardcore") \
 X(ABOUT0, "poucos eventos, avisos longos, parada folgada", "few events, early warnings, wide stopping zone", "pocos eventos, avisos largos, parada holgada") \
 X(ABOUT1, "o turno como ele é", "the shift as it really is", "el turno tal como es") \
 X(ABOUT2, "eventos frequentes, parada precisa", "frequent events, precise stops", "eventos frecuentes, parada precisa") \
 X(ABOUT3, "sem ajudas, sem folga, animais teimosos", "no aids, no slack, stubborn animals", "sin ayudas, sin margen, animales tercos") \
 X(BIOME0, "campos verdes", "green fields", "campos verdes") X(BIOME1, "serra", "highlands", "sierra") X(BIOME2, "cerrado", "savanna", "sabana") \
 X(BIOME3, "outono", "autumn", "otoño") X(BIOME4, "deserto", "desert", "desierto") X(BIOME5, "neve", "snow", "nieve") \
 X(PERIOD0, "manhã", "morning", "mañana") X(PERIOD1, "meio-dia", "noon", "mediodía") X(PERIOD2, "entardecer", "dusk", "atardecer") X(PERIOD3, "noite de lua", "moonlit night", "noche de luna") \
 X(TERRAIN0, "planície", "plains", "llanura") X(TERRAIN1, "colinas", "hills", "colinas") X(TERRAIN2, "morros", "mountains", "montañas") X(TERRAIN3, "penhasco", "cliff", "acantilado") \
 X(TERRAIN4, "desfiladeiro", "canyon", "desfiladero") X(TERRAIN5, "ponte sobre o vale", "bridge over the valley", "puente sobre el valle") X(TERRAIN6, "lago", "lake", "lago") \
 X(ANIMAL0, "vaca", "cow", "vaca") X(ANIMAL1, "boi bravo", "angry bull", "toro bravo") X(ANIMAL2, "ovelha", "sheep", "oveja") X(ANIMAL3, "cavalo", "horse", "caballo") X(ANIMAL4, "porco", "pig", "cerdo") X(ANIMAL5, "veado", "deer", "ciervo") \
 X(LOST_LIFE, "%s (-1 vida)", "%s (-1 life)", "%s (-1 vida)") \
 X(SHUT_DOORS, "Feche as portas antes de partir (F)", "Close the doors before leaving (F)", "Cierra las puertas antes de salir (F)") \
 X(REVERSE_ON, "Ré engatada", "Reverse engaged", "Marcha atrás puesta") \
 X(FORWARD_ON, "Marcha à frente", "Forward gear", "Marcha adelante") \
 X(STOP_TO_REVERSE, "Pare o trem para inverter a marcha", "Stop the train to change direction", "Detén el tren para invertir la marcha") \
 X(CURVE_CRASH, "Excesso de velocidade! O trem quase descarrilou", "Overspeed! The train almost derailed", "¡Exceso de velocidad! El tren casi descarrila") \
 X(RUN_OVER, "Atropelamento: %s na linha!", "You ran over a %s!", "¡Atropellaste: %s en la vía!") \
 X(HIT_TREE, "O trem bateu na árvore caída!", "The train hit the fallen tree!", "¡El tren chocó con el árbol caído!") \
 X(RAN_SIGNAL, "Você avançou o sinal vermelho!", "You ran the red light!", "¡Te saltaste la señal roja!") \
 X(ONLY_STOPPED, "Só dá para descer com o trem parado", "You can only get off when stopped", "Solo puedes bajar con el tren parado") \
 X(BACK_TO_CAB, "Volte até a cabine da locomotiva para subir", "Go back to the cab to board", "Vuelve a la cabina para subir") \
 X(LINE_CLEARED, "Linha desobstruída! Volte para a cabine", "Track cleared! Back to the cab", "¡Vía despejada! Vuelve a la cabina") \
 X(BRAKES_FIXED, "Freios consertados!", "Brakes fixed!", "¡Frenos reparados!") \
 X(ANIMAL_ALERT, "Atenção! Animal na linha (%s). Freie e buzine!", "Watch out! Animal on the track (%s). Brake and honk!", "¡Atención! Animal en la vía (%s). ¡Frena y toca la bocina!") \
 X(TREE_ALERT, "Rádio: árvore caída à frente. Pare e desça para removê-la!", "Radio: fallen tree ahead. Stop and get off to remove it!", "Radio: árbol caído. ¡Detente y baja a quitarlo!") \
 X(SIGNAL_ALERT, "Sinal vermelho à frente: pare antes dele!", "Red signal ahead: stop before it!", "Señal roja: ¡detente antes de ella!") \
 X(BRAKE_ALERT, "PANE NOS FREIOS! Pare, desça e conserte o vagão marcado", "BRAKE FAILURE! Stop, get off and repair the marked car", "¡AVERÍA DE FRENOS! Detente y repara el vagón marcado") \
 X(BULL_CHARGE, "O boi está investindo! Grite (ESPAÇO) quando chegar perto", "The bull is charging! Shout (SPACE) when it gets close", "¡El toro embiste! Grita (ESPACIO) cuando se acerque") \
 X(BULL_HIT, "O boi bravo te acertou!", "The angry bull got you!", "¡El toro bravo te alcanzó!") \
 X(LINE_FREE, "Linha livre!", "Track is clear!", "¡Vía libre!") \
 X(LEFT_BEHIND, "Passageiros ficaram para trás: %d", "Passengers left behind: %d", "Pasajeros que se quedaron: %d") \
 X(SICK_SAVED, "Passageiro doente entregue aos médicos. Muito bem!", "Sick passenger delivered to the doctors. Well done!", "Pasajero enfermo entregado a los médicos. ¡Muy bien!") \
 X(PERFECT, "Parada perfeita! +%d", "Perfect stop! +%d", "¡Parada perfecta! +%d") \
 X(STOPPED_AT, "Parada em %s +%d", "Stopped at %s +%d", "Parada en %s +%d") \
 X(ALIGN, "Pare alinhado ao marco verde da plataforma para abrir as portas", "Stop at the green platform marker to open the doors", "Detente junto a la marca verde para abrir las puertas") \
 X(PASSED, "Você passou direto por %s!", "You skipped %s!", "¡Pasaste de largo por %s!") \
 X(Q_CHANGE, "Passageiro: a passagem é R$%d, paguei com R$%d. O troco?", "Passenger: the fare is $%d, I paid $%d. My change?", "Pasajero: el billete cuesta $%d, pagué $%d. ¿El cambio?") \
 X(MONEY, "R$%d", "$%d", "$%d") \
 X(Q_NEXT, "Passageiro: qual é a próxima estação?", "Passenger: what is the next station?", "Pasajero: ¿cuál es la próxima estación?") \
 X(Q_FAR, "Passageiro: quanto falta para a próxima estação?", "Passenger: how far is the next station?", "Pasajero: ¿cuánto falta para la próxima estación?") \
 X(PROF_ARRIVES, "O Professor de Matemática quer falar com você: 2 contas!", "The Math Professor wants you: 2 sums!", "¡El Profesor de Matemáticas te busca: 2 cuentas!") \
 X(PROF_Q, "Professor de Matemática (%d/2): quanto é %s?", "Math Professor (%d/2): what is %s?", "Profesor de Matemáticas (%d/2): ¿cuánto es %s?") \
 X(PROF_WIN, "O professor aprovou! +200", "The professor approves! +200", "¡El profesor aprueba! +200") \
 X(PROF_LOSE, "Reprovado! A satisfação caiu pela metade", "You failed! Satisfaction cut in half", "¡Suspendido! La satisfacción cayó a la mitad") \
 X(HAPPY, "Passageiro satisfeito! +75", "Happy passenger! +75", "¡Pasajero satisfecho! +75") \
 X(WRONG, "Resposta errada... o passageiro reclamou", "Wrong answer... the passenger complained", "Respuesta errónea... el pasajero se quejó") \
 X(IGNORED, "Você ignorou o passageiro!", "You ignored the passenger!", "¡Ignoraste al pasajero!") \
 X(RAIN, "Começou a chover: os freios respondem menos", "It started raining: weaker brakes", "Empezó a llover: los frenos responden menos") \
 X(FOG, "Neblina na linha: atenção redobrada", "Fog on the line: stay alert", "Niebla en la vía: mucha atención") \
 X(GREEN, "Sinal verde, pode seguir", "Green light, go ahead", "Señal verde, adelante") \
 X(SICK_ALERT, "Um passageiro passou mal! Chegue logo à próxima estação", "A passenger is sick! Hurry to the next station", "¡Un pasajero se siente mal! Llega pronto a la estación") \
 X(SICK_DIED, "O passageiro doente não foi socorrido a tempo!", "The sick passenger did not get help in time!", "¡El pasajero enfermo no fue atendido a tiempo!") \
 X(P_CUT, "ESPAÇO: cortar a árvore (%d)", "SPACE: chop the tree (%d)", "ESPACIO: cortar el árbol (%d)") \
 X(P_FIX, "ESPAÇO: consertar o freio (%d)", "SPACE: repair the brake (%d)", "ESPACIO: reparar el freno (%d)") \
 X(P_SHOO, "ESPAÇO: espantar o animal", "SPACE: shoo the animal", "ESPACIO: espantar al animal") \
 X(P_BOARD, "E: subir na locomotiva", "E: board the locomotive", "E: subir a la locomotora") \
 X(P_WALK, "WASD: andar   SHIFT: correr   ESPAÇO: gritar", "WASD: walk   SHIFT: run   SPACE: shout", "WASD: andar   SHIFT: correr   ESPACIO: gritar") \
 X(P_CLOSE, "F: fechar as portas e partir", "F: close the doors and go", "F: cerrar las puertas y salir") \
 X(P_OPEN, "F: abrir as portas", "F: open the doors", "F: abrir las puertas") \
 X(P_BACK, "Passou do ponto: R engata a ré", "You overshot: R engages reverse", "Te pasaste: R pone marcha atrás") \
 X(P_GETOFF, "E: descer do trem", "E: get off the train", "E: bajar del tren") \
 X(P_DRIVE, "W: acelerar   S: frear   ESPAÇO: emergência   H: buzina", "W: throttle   S: brake   SPACE: emergency   H: horn", "W: acelerar   S: frenar   ESPACIO: emergencia   H: bocina") \
 X(P_ARRIVING, "Estação chegando: comece a frear (%d m)", "Station ahead: start braking (%d m)", "Estación cerca: empieza a frenar (%d m)") \
 X(SHIFT_START, "Turno iniciado! Atenda %d estações. Próxima: %s", "Shift started! Serve %d stations. Next: %s", "¡Turno iniciado! Atiende %d estaciones. Próxima: %s") \
 X(REVOLT, "Os passageiros se revoltaram!", "The passengers rioted!", "¡Los pasajeros se amotinaron!") \
 X(H_SCORE, "Pontos  %d", "Score  %d", "Puntos  %d") \
 X(H_STATIONS, "Estações  %d/8", "Stations  %d/8", "Estaciones  %d/8") \
 X(H_ONBOARD, "A bordo  %d", "On board  %d", "A bordo  %d") \
 X(H_IN, "em %s", "in %s", "en %s") \
 X(H_MOOD, "Satisfação", "Satisfaction", "Satisfacción") \
 X(H_MAX, "máx", "max", "máx") \
 X(H_CURVE, "Curva à frente: %d km/h", "Curve ahead: %d km/h", "Curva adelante: %d km/h") \
 X(H_EMERGENCY, "EMERGÊNCIA!", "EMERGENCY!", "¡EMERGENCIA!") \
 X(H_REVERSE, "RÉ", "REVERSE", "MARCHA ATRÁS") \
 X(H_LEVER, "freio | tração", "brake | power", "freno | tracción") \
 X(H_BRAKING, "frenagem ~%d m", "stopping ~%d m", "frenado ~%d m") \
 X(H_ANIMALS, "ANIMAIS NA LINHA", "ANIMALS ON TRACK", "ANIMALES EN LA VÍA") \
 X(H_TREE, "ÁRVORE CAÍDA", "FALLEN TREE", "ÁRBOL CAÍDO") \
 X(H_SIGNAL, "SINAL VERMELHO", "RED SIGNAL", "SEÑAL ROJA") \
 X(H_BRAKEFAIL, "PANE NOS FREIOS", "BRAKE FAILURE", "AVERÍA DE FRENOS") \
 X(H_SICK, "PASSAGEIRO PASSANDO MAL: %d s", "SICK PASSENGER: %d s", "PASAJERO ENFERMO: %d s") \
 X(H_SLOW, "REDUZA A VELOCIDADE!", "SLOW DOWN!", "¡REDUCE LA VELOCIDAD!") \
 X(OVER, "FIM DE JOGO", "GAME OVER", "FIN DEL JUEGO") \
 X(OVER_LIVES, "%s perdeu as 4 vidas", "%s lost all 4 lives", "%s perdió las 4 vidas") \
 X(OVER_SCORE, "Pontos: %d   Estações: %d", "Score: %d   Stations: %d", "Puntos: %d   Estaciones: %d") \
 X(OVER_KEYS, "ENTER: novo mundo (nova seed)     ESC: menu", "ENTER: new world (new seed)     ESC: menu", "ENTER: mundo nuevo (nueva seed)     ESC: menú") \
 X(WIN, "TURNO CONCLUÍDO!", "SHIFT COMPLETE!", "¡TURNO COMPLETADO!") \
 X(WIN_SCORE, "Pontos: %d   Entregues: %d", "Score: %d   Delivered: %d", "Puntos: %d   Entregados: %d") \
 X(WIN_LIVES, "Vidas restantes: %d", "Lives left: %d", "Vidas restantes: %d") \
 X(WIN_KEYS, "ENTER: continuar em modo livre     ESC: menu", "ENTER: keep driving freely     ESC: menu", "ENTER: seguir en modo libre     ESC: menú") \
 X(PAUSED, "PAUSADO", "PAUSED", "EN PAUSA") \
 X(M_RESUME, "Continuar", "Resume", "Continuar") \
 X(M_HELP, "Comandos", "Controls", "Controles") \
 X(M_RESTART, "Reiniciar (mesmo mapa)", "Restart (same map)", "Reiniciar (mismo mapa)") \
 X(M_NEW, "Novo mapa", "New map", "Mapa nuevo") \
 X(M_LANG, "Idioma: %s", "Language: %s", "Idioma: %s") \
 X(M_QUIT, "Sair do jogo", "Quit game", "Salir del juego") \
 X(M_KEYS, "W/S ou mouse: escolher     ENTER: confirmar     ESC: voltar", "W/S or mouse: choose     ENTER: confirm     ESC: back", "W/S o ratón: elegir     ENTER: confirmar     ESC: volver") \
 X(C_TITLE, "COMANDOS", "CONTROLS", "CONTROLES") \
 X(C_PAD, "Controle: RB/LB tração e freio, LT emergência, A portas/ação, X descer, B buzina, START menu", "Gamepad: RB/LB power and brake, LT emergency, A doors/action, X get off, B horn, START menu", "Mando: RB/LB tracción y freno, LT emergencia, A puertas/acción, X bajar, B bocina, START menú") \
 X(C_BACK, "ESC ou ENTER: voltar", "ESC or ENTER: back", "ESC o ENTER: volver") \
 X(C_POWER, "mais tração / mais freio", "more power / more brake", "más tracción / más freno") \
 X(C_EMERG, "freio de emergência", "emergency brake", "freno de emergencia") \
 X(C_HORN, "buzina", "horn", "bocina") \
 X(C_DOORS, "abrir e fechar as portas", "open and close the doors", "abrir y cerrar las puertas") \
 X(C_REV, "ré (parado)", "reverse (when stopped)", "marcha atrás (parado)") \
 X(C_EXIT, "descer e subir do trem (parado)", "get off and on (when stopped)", "bajar y subir del tren (parado)") \
 X(C_ANSWER, "responder ao passageiro", "answer the passenger", "responder al pasajero") \
 X(C_WALK, "andar (SHIFT corre)", "walk (SHIFT runs)", "andar (SHIFT corre)") \
 X(C_ACT, "gritar, cortar, consertar", "shout, chop, repair", "gritar, cortar, reparar") \
 X(C_CAM, "câmera, girar, zoom", "camera, rotate, zoom", "cámara, girar, zoom") \
 X(C_SOUND, "som", "sound", "sonido") \
 X(C_MENU, "este menu", "this menu", "este menú") \
 X(K_THROTTLE, "W / S", "W / S", "W / S") \
 X(K_SPACE, "ESPAÇO", "SPACE", "ESPACIO") \
 X(K_WALK, "A pé: WASD", "On foot: WASD", "A pie: WASD") \
 X(K_ACT, "A pé: ESPAÇO", "On foot: SPACE", "A pie: ESPACIO") \
 X(K_CAM, "C / mouse", "C / mouse", "C / ratón")

enum Str {
#define X(id, pt, en, es) S_##id,
    STRINGS(X)
#undef X
    S_COUNT
};

extern Lang language;
const char* tr(int id);
// tr() com argumentos no estilo printf.
std::string trf(int id, ...);
