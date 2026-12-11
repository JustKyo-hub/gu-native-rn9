// The settings menu's chat (S32) and room keys (S35), included by settings_panel.cpp in its own namespace: the port's
// chat (runtime/chat/chat.h, after tabarong's designs PORT_CHAT.md and MATCHMAKING_KEY_GENERATOR.md) on two pages of
// their own, Chat and Friends (View::Chat, View::Friends), opened from Multiplayer (chat_entry_rows); the question before
// the relays connect the first time (View::ChatOn); the matchmaking key's Generate a key and Share it in the chat. The
// MH4U port has the same pages (app_native/settings_chat.inc), with a room's address and password for the key.
// The chat's settings are its own (chat.txt beside the settings), applied at once: Save and Discard leave them. Its texts
// carry their Spanish beside them (cs here, runtime/chat/chat_text.cpp for the chat's own).

int g_chat = -1;  // the chat the page shows (FRIEND: with g_chat_peer, a friend's key); -1: not picked yet (the hub's
std::string g_chat_peer;  // while in one, else Global)
const char *cs(const char *en, const char *es) {
    chat::set_spanish((s.editing ? s.draft.language : config_language()) == 1);
    return chat::t(en, es);
}
std::string chat_hosts() {  // (the relays without wss://, for the question and the help)
    std::string all;
    for (const std::string &r : chat::relays()) all += (all.empty() ? "" : ", ") + (r.rfind("wss://", 0) == 0 ? r.substr(6) : r);
    return all;
}
std::string chat_on_detail() {
    char b[2048];
    snprintf(b, sizeof b,
             cs("The online chat (Global, General and friends) connects this device to public Nostr relays that anyone can use: "
                "%s. As with any server on the internet, they can see your IP address, and anyone can read Global and "
                "General: never share anything private there. While it is on, your chat name, your game and whether you "
                "are in a hub or room can be seen by anyone, so your friends find you. Messages to a friend are encrypted "
                "on this device. The "
                "project runs no server and there is no account: you are a key made on this device (your friend code). "
                "Nothing is saved anywhere, and the chat works only while you are connected. You can turn it off or choose "
                "other relays at any time. The hub's chat needs none of this.",
                "El chat en línea (Global, General y amigos) conecta este dispositivo a relés públicos de Nostr que cualquiera "
                "puede usar: %s. Como cualquier servidor de internet, ven tu dirección IP, y cualquiera puede leer Global y "
                "General: nunca compartas nada privado ahí. Mientras está activo, cualquiera puede ver tu nombre en el "
                "chat, tu juego y si estás en una sala, para que tus amigos te encuentren. Los mensajes a un amigo se "
                "cifran en este dispositivo. El "
                "proyecto no tiene servidores y no hay cuentas: eres una clave creada en este dispositivo (tu código de "
                "amigo). No se guarda nada en ningún lado, y el chat funciona solo mientras estás conectado. Puedes "
                "apagarlo o elegir otros relés cuando quieras. El chat de la sala no necesita nada de esto."),
             chat_hosts().c_str());
    return b;
}
// The relays on: the first time, the question says what it means
void chat_turn_on() {
    if (chat::notice_seen()) {
        chat::set_enabled(true);
        return;
    }
    push(View::ChatOn, "dialog.cancel");
}
void chat_open(int channel, const std::string &peer) {
    g_chat = channel, g_chat_peer = peer;
    if (s.view == View::Chat) focus("chat.say");
    else push(View::Chat, "chat.say");
}
// A key or room shared in the chat: where to (the hub's own players are already in it: friends online, Global, General)
void chat_share(int kind, const std::string &a, const std::string &b) {
    std::vector<std::string> names;
    std::vector<std::pair<int, std::string>> to;
    for (const chat::Person &p : chat::people())
        if (p.is_friend && p.mutual && p.online) names.push_back(fmt("%s (%s)", p.name.c_str(), cs("friend", "amigo"))), to.push_back({chat::FRIEND, p.id});
    names.push_back(chat::channel_name(chat::GENERAL)), to.push_back({chat::GENERAL, ""});
    names.push_back(chat::channel_name(chat::GLOBAL)), to.push_back({chat::GLOBAL, ""});
    Row row;
    row.id = "chat.share", row.title = cs("Share it with", "Compartirla con");
    choices(row, names, -1, [to, kind, a, b](int i) {
        std::string why;
        if (i < 0 || i >= (int)to.size()) return;
        if (!chat::share(to[i].first, to[i].second, kind, a, b, &why)) s.error = chat::explain(why);
        else chat_open(to[i].first, to[i].second);
    });
}
// S35: a new key for the matchmaking key's row: 128 random bits made here (no server asked), copied for the friends
void chat_new_key() {
    const std::string key = chat::new_key();
    SDL_strlcpy(s.draft.ldn_key, key.c_str(), sizeof s.draft.ldn_key);
    g_custom_key = key;
    const bool copied = SDL_SetClipboardText(key.c_str());
    overlay_notice(cs("New matchmaking key", "Nueva clave de emparejamiento"),
                   copied ? cs("Copied. Save, then share it in the chat (Share it in the chat) or paste it to your friends: "
                               "with the same hub server and key you see each other's hubs.",
                               "Copiada. Guarda, y compártela en el chat (Compartirla en el chat) o pégasela a tus amigos: "
                               "con el mismo servidor de salas y clave se ven las salas entre ustedes.")
                          : cs("It could not be copied: it shows in the row. Save, then share it in the chat.",
                               "No se pudo copiar: se ve en la fila. Guarda, y compártela en el chat."));
    fprintf(stderr, "[settings] a new matchmaking key was generated (%s)\n", copied ? "copied" : "not copied");
}
// The hub server a key goes with, by its name (the default one named, so a friend with another one set gets this one)
std::string chat_server_name() {
    char server[sizeof s.draft.ldn_server];
    return ldn_server_name(s.draft.ldn_server, server, sizeof server) ? std::string(server) : std::string();
}
// Multiplayer's rows under the key: share it in the chat
void chat_key_rows(std::vector<Row> &r) {
    const std::string key = s.draft.ldn_key, server = chat_server_name();
    action(r, "key.share", cs("Share it in the chat", "Compartirla en el chat"),
           [key, server]() {
               if (!chat::enabled()) {
                   chat_turn_on();
                   return;
               }
               chat_share(chat::SHARE_KEY, server, key);
           },
           !key.empty());
    r.back().help = cs("Sends the hub server and the matchmaking key above to a friend online, or to General or Global, as a "
                       "line they can use with one tap. With the same server and key, you see each other's hubs. Generate "
                       "a key in the key's row.",
                       "Manda el servidor de salas y la clave de emparejamiento de arriba a un amigo en línea, o a General o "
                       "Global, como una línea que se usa con un toque. Con el mismo servidor y clave, se ven las salas entre "
                       "ustedes. Genera una clave en la fila de la clave.");
}
// A key from a line of the chat (1.1: one tap): the key and its hub server saved at once - live, the game's next search in
// the Gathering Hall lists the hubs with it - and the same in the menu's draft, so a Save later keeps them. Not saved (the
// file can't be written): in the draft, on the Multiplayer page, as before (Save keeps it)
void chat_use_share(const chat::Line &l) {
    if (l.share != chat::SHARE_KEY) return;
    Config c = config_editable();
    SDL_strlcpy(c.ldn_key, l.share_b.c_str(), sizeof c.ldn_key);
    if (!l.share_a.empty()) SDL_strlcpy(c.ldn_server, l.share_a.c_str(), sizeof c.ldn_server);
    char error[512];
    for (Config *x : {&s.draft, &s.saved}) {
        SDL_strlcpy(x->ldn_key, c.ldn_key, sizeof x->ldn_key);
        SDL_strlcpy(x->ldn_server, c.ldn_server, sizeof x->ldn_server);
    }
    if (config_save(&c, error, sizeof error)) {
        fprintf(stderr, "[settings] a matchmaking key from the chat was saved (hub server %s)\n", c.ldn_server[0] ? c.ldn_server : "the default");
        overlay_notice(cs("Matchmaking key", "Clave de emparejamiento"),
                       cs("Set from the chat and saved. In the game, search for hubs at the Gathering Hall: the ones with this key show.",
                          "Puesta desde el chat y guardada. En el juego, busca salas en el Salón de reuniones: salen las que tienen esta clave."));
        return;
    }
    fprintf(stderr, "[settings] a matchmaking key from the chat could not be saved: %s\n", error);
    for (int i = 0; i < g_nsettings; i++)  // (which one: the menu's Save stops on it too)
        if (!config_valid(&g_settings[i], &c)) {
            fprintf(stderr, "[settings] (the setting not valid: [%s] %s)\n", g_settings[i].section, g_settings[i].key);
            break;
        }
    SDL_strlcpy(s.saved.ldn_key, config_editable().ldn_key, sizeof s.saved.ldn_key);  // (the draft keeps it: Save)
    SDL_strlcpy(s.saved.ldn_server, config_editable().ldn_server, sizeof s.saved.ldn_server);
    first_page(3);  // (Multiplayer: page_ids)
    focus("key");
    overlay_notice(cs("Matchmaking key", "Clave de emparejamiento"),
                   cs("Set from the chat: Save to keep it. Then the hubs with this key show in the game's search.",
                      "Puesta desde el chat: Guarda para conservarla. Así las salas con esta clave salen en la búsqueda del juego."));
}
// (1.1) From the chat itself: invite to your hubs - the hub server and the matchmaking key as saved, sent to a friend online,
// General or Global as a line they use with one tap; then the game's search shows them your hubs. Without a key every hub
// on the server shows to everyone: nothing to share
void chat_invite_row(std::vector<Row> &r) {
    const std::string key = s.saved.ldn_key;
    char server[sizeof s.saved.ldn_server];
    const std::string at = ldn_server_name(s.saved.ldn_server, server, sizeof server) ? std::string(server) : std::string();
    action(r, "chat.invite", cs("Invite to your hubs", "Invitar a tus salas"), [key, at]() { chat_share(chat::SHARE_KEY, at, key); },
           !key.empty() && !at.empty());
    r.back().help = !key.empty() && !at.empty()
                        ? cs("Sends your hub server and matchmaking key to a friend online, or to General or Global, as a line they "
                             "use with one tap: then your hubs show in their game's search.",
                             "Manda tu servidor de salas y tu clave de emparejamiento a un amigo en línea, o a General o Global, "
                             "como una línea que se usa con un toque: así tus salas salen en la búsqueda de su juego.")
                        : cs("First generate a matchmaking key in Multiplayer (and Save): with it, only those you invite see your hubs.",
                             "Primero genera una clave de emparejamiento en Multijugador (y Guarda): con ella, solo los que invitas ven tus salas.");
}

// The hub's chat: a switch of its own, off as it comes (1.0). On, the hub's lines come here and over the game, and in a
// hub the chat button shows; off, the port's chat takes no part in the hub (its lines are passed on unread)
void chat_hub_row(std::vector<Row> &r) {
    Row row;
    row.id = "chat.hub", row.title = chat::hub_chat_name();
    const bool on = chat::hub_chat();
    row.toggle = on, row.value = on ? cs("On", "Activo") : cs("Off", "Apagado");
#ifdef __ANDROID__
    row.help = cs("Talk with everyone in the hub you are in. On: their lines show here and over the game, and in a hub the "
                  "chat button opens the chat. It travels with the hub itself: no relay, nothing leaves the hub.",
                  "Habla con todos los de la sala en la que estás. Activo: sus líneas se ven acá y sobre el juego, y en una "
                  "sala el botón del chat abre el chat. Viaja con la sala misma: sin relés, nada sale de la sala.");
#else
    row.help = cs("Talk with everyone in the hub you are in. On: their lines show here and over the game. It travels with "
                  "the hub itself: no relay, nothing leaves the hub.",
                  "Habla con todos los de la sala en la que estás. Activo: sus líneas se ven acá y sobre el juego. Viaja con "
                  "la sala misma: sin relés, nada sale de la sala.");
#endif
    row.activate = []() { chat::set_hub_chat(!chat::hub_chat()); };
    row.adjust = [](int d) { chat::set_hub_chat(d > 0); };
    r.push_back(std::move(row));
}
// The relays' row: their state (a tap turns them on or off), the players online
void chat_status_row(std::vector<Row> &r) {
    int up = 0, total = 0;
    const chat::Status st = chat::status(&up, &total);
    Row row;
    row.id = "chat.status", row.title = cs("Online chat", "Chat en línea");
    row.value = chat::status_text(st, up, total);
    if (st == chat::ONLINE) row.value += fmt(" - %d %s", chat::online_count(), cs("online", "en línea"));
    row.toggle = st == chat::UNAVAILABLE ? -1 : chat::enabled() ? 1 : 0;
    row.warn = st == chat::NO_RELAY;
    row.enabled = st != chat::UNAVAILABLE;
    row.help = std::string(cs("Global, General and your friends travel through public relays (", "Global, General y tus amigos viajan por relés públicos (")) +
               chat_hosts() + cs("), only while this is on. The hub's chat needs no relay.", "), solo mientras esto está activo. El chat de la sala no necesita relés.");
    if (st == chat::NO_RELAY && !chat::status_reason().empty()) row.help += "\n" + chat::status_reason();
    row.activate = []() {
        if (chat::enabled()) chat::set_enabled(false);
        else chat_turn_on();
    };
    row.adjust = [](int d) {
        if (d > 0 && !chat::enabled()) chat_turn_on();
        if (d < 0) chat::set_enabled(false);
    };
    r.push_back(std::move(row));
    if (chat::enabled())  // (the phone shows the switch alone: the relays' state under it)
        note(r, "chat.state", chat::status_text(st, up, total) + (st == chat::ONLINE ? fmt(", %d %s", chat::online_count(), cs("online", "en línea")) : std::string()));
}
// The chat page: which chat, Say something, its last lines, the newest first right under Say something so a new one is seen
// without scrolling (the sender's name over each, as tabarong's panel), the people in it (a tap: add as a friend, mute,
// block), and the chat's options
// (1.0.2, the owner's) The chat window played by touch: its first row is the text to say and Send beside it, drawn by
// touch_panel (a tap there types: chat_say_open), the chat's lines under it and the rest at the end. With a controller,
// or in a desktop's menu, Say something stays a row
bool chat_strip() { return true; }  // (a handheld with buttons too: the rows say, chat_page_rows; 1.0.2: a desktop's too, afloat)
// The chat's options (the switches, Friends, the lines over the game, the button...): a page of their own, the same view
// with s.at "chat/options", opened by the window's gear (chat_options_open); Back goes back to the chat
bool chat_options() { return s.view == View::Chat && s.at == "chat/options"; }
void chat_options_open() {
    push(View::Chat, "chat.channel");
    s.at = "chat/options";
}
// The chats to pick: the hub's, General, Global, each friend (names with the lines not read; to: what each is)
int chat_channel_lists(std::vector<std::string> &names, std::vector<std::pair<int, std::string>> &to) {
    int at = 0;
    for (int c : {chat::HUB, chat::GENERAL, chat::GLOBAL}) {
        int n = chat::unread(c);
        names.push_back(chat::channel_name(c) + (n ? fmt(" (%d)", n) : std::string()));
        to.push_back({c, ""});
        if (g_chat == c) at = (int)to.size() - 1;
    }
    for (const chat::Person &p : chat::people())
        if (p.is_friend) {
            int n = chat::unread(chat::FRIEND, p.id);
            names.push_back(std::string(cs("Friend: ", "Amigo: ")) + p.name + (n ? fmt(" (%d)", n) : std::string()));
            to.push_back({chat::FRIEND, p.id});
            if (g_chat == chat::FRIEND && g_chat_peer == p.id) at = (int)to.size() - 1;
        }
    return at;
}
// The chat window's tabs (1.0.2, after tabarong's floating chat, in place of the picker): the chats there are now - the
// hub's while its chat is on and a hub is up, General, Global and Friends while the online chat is on -, each with its
// lines not read. Friends: one friend's private talk at a time, the arrows under the tabs go to the others
struct ChatTab {
    int channel;
    std::string name;
    int unread;
};
std::vector<ChatTab> chat_tabs() {
    std::vector<ChatTab> t;
    if (chat::hub_chat() && chat::hub_up())
        t.push_back({chat::HUB, chat::channel_name(chat::HUB), chat::unread(chat::HUB)});
    if (chat::enabled()) {
        t.push_back({chat::GENERAL, chat::channel_name(chat::GENERAL), chat::unread(chat::GENERAL)});
        t.push_back({chat::GLOBAL, chat::channel_name(chat::GLOBAL), chat::unread(chat::GLOBAL)});
        t.push_back({chat::FRIEND, cs("Friends", "Amigos"), chat::unread(chat::FRIEND)});
    }
    return t;
}
std::vector<chat::Person> chat_friends() {
    std::vector<chat::Person> f;
    for (const chat::Person &p : chat::people())
        if (p.is_friend && !p.blocked) f.push_back(p);
    return f;
}
std::string g_friend_last;  // (the friend talked with last: the Friends tab goes back to them)
void chat_pick_tab(int channel) {
    if (channel != chat::FRIEND) {
        g_chat = channel, g_chat_peer.clear();
        return;
    }
    if (g_chat == chat::FRIEND)
        return;
    const std::vector<chat::Person> friends = chat_friends();
    std::string pick;  // (a friend with lines not read, or the one talked with last, or the first)
    for (const chat::Person &p : friends)
        if (pick.empty() && chat::unread(chat::FRIEND, p.id)) pick = p.id;
    for (const chat::Person &p : friends)
        if (pick.empty() && p.id == g_friend_last) pick = p.id;
    if (pick.empty() && !friends.empty()) pick = friends[0].id;
    g_chat = chat::FRIEND, g_chat_peer = pick;
}
void chat_step_friend(int by) {  // (the friend row's arrows)
    const std::vector<chat::Person> friends = chat_friends();
    if (friends.empty()) return;
    int at = 0;
    for (size_t i = 0; i < friends.size(); i++)
        if (friends[i].id == g_chat_peer) at = (int)i;
    at = (at + by + (int)friends.size()) % (int)friends.size();
    g_chat = chat::FRIEND, g_chat_peer = friends[at].id;
}
bool chat_can_say() {
    if (g_chat == chat::HUB) return chat::hub_chat() && chat::hub_up();
    if (g_chat == chat::FRIEND && g_chat_peer.empty()) return false;  // (the Friends tab with no friend yet)
    return chat::enabled();
}
std::string chat_title() {  // (the window's header: which chat it is)
    std::string name = g_chat == chat::FRIEND ? std::string(cs("Friend", "Amigo")) : chat::channel_name(g_chat < 0 ? chat::GLOBAL : g_chat);
    if (g_chat == chat::FRIEND)
        for (const chat::Person &p : chat::people())
            if (p.id == g_chat_peer) name += ": " + p.name;
    return std::string(cs("Chat", "Chat")) + " \xc2\xb7 " + name;
}
void chat_say_open() {
    const int ch = g_chat;
    const std::string peer = g_chat_peer;
    keyboard(chat_title(), "", chat::max_text(), [ch, peer](const std::string &typed, std::string &error) {
        std::string why;
        if (typed.empty() || chat::say(ch, peer, typed, &why)) return true;
        error = chat::explain(why);
        return false;
    });
    s.keyboard.chat = true;  // (the chat window's: the text and Send at its top, the lines under them)
}
void chat_page_rows(std::vector<Row> &r) {
    cs("", "");  // (the language)
    std::vector<chat::Person> people = chat::people();
    if (g_chat < 0) g_chat = chat::hub_chat() && chat::hub_up() ? chat::HUB : chat::GLOBAL;
    {  // (a hub up since the page last showed and the online chat off: the hub's chat, not the Global or General that a
       // page first seen in town had picked, which only says to turn the online chat on; picking them again stays)
        static bool hub_was_up;
        const bool hub_now = chat::hub_chat() && chat::hub_up();
        if (hub_now && !hub_was_up && !chat::enabled() && (g_chat == chat::GLOBAL || g_chat == chat::GENERAL)) g_chat = chat::HUB;
        hub_was_up = hub_now;
    }
    bool found = g_chat != chat::FRIEND || (g_chat_peer.empty() && chat_friends().empty());  // (the Friends tab, none yet)
    for (const chat::Person &p : people)
        if (g_chat == chat::FRIEND && p.id == g_chat_peer && p.is_friend) found = true;
    if (!found) g_chat = chat::GLOBAL, g_chat_peer.clear();
    if (g_chat == chat::FRIEND && !g_chat_peer.empty())
        g_friend_last = g_chat_peer;
    if (chat_strip() && !chat_options()) {  // (1.0.2: the tabs - a chat no longer there, the first one there is)
        const std::vector<ChatTab> tabs = chat_tabs();
        if (!tabs.empty() && std::none_of(tabs.begin(), tabs.end(), [](const ChatTab &t) { return t.channel == g_chat; }))
            chat_pick_tab(tabs[0].channel);
    }
    // (1.0.2, the owner's: the chat as a chat window - the text and Send at its top, the lines under them, so the phone's
    // keyboard leaves them in sight; the chat picked, the switches, Friends and the options at the end. With a controller
    // the chat picked and Say something stay first, as rows)
    const bool strip = chat_strip(), options = chat_options(), chat_alone = strip && !options;
    auto channel_row = [&]() {  // the chat shown: Global, General, the hub, each friend
        std::vector<std::string> names;
        std::vector<std::pair<int, std::string>> to;
        int at = chat_channel_lists(names, to);
        add_choice(r, "chat.channel", cs("Chat", "Chat"), at, names, [to](int i) {
            if (i >= 0 && i < (int)to.size()) g_chat = to[i].first, g_chat_peer = to[i].second;
        });
        r.back().help = chat::channel_help(g_chat);
    };
    const bool hub_on = chat::hub_chat(), can = chat_can_say();
    // (a controller in hand, a handheld's buttons: Say something and the chat's options as rows too, the buttons reach them)
#ifdef __ANDROID__
    const bool pad = host_input_real_pad();
#else
    const bool pad = false;  // (1.0.2: a desktop's chat window floats, worked with the mouse: settings_panel.cpp chat_floating)
#endif
    if (chat_alone && pad)
        action(r, "chat.say", cs("Say something", "Decir algo"), []() { chat_say_open(); }, can);
    if (!strip) {
        channel_row();
        action(r, "chat.say", cs("Say something", "Decir algo"), []() { chat_say_open(); }, can);
        r.back().help = fmt("%s %d %s", cs("Up to", "Hasta"), (int)chat::max_text(), cs("characters. The keyboard's Enter sends it.", "caracteres. El Enter del teclado lo manda."));
    }
    if (options)
        channel_row();
    if (!can && !options && g_chat == chat::FRIEND && g_chat_peer.empty() && chat::enabled())
        note(r, "chat.why", cs("No friends yet: add one by their friend code in the chat's options (the gear above), Friends.",
                               "Todavía no tienes amigos: agrega uno con su código de amigo en las opciones del chat (el engranaje de arriba), Amigos."));
    else if (!can && !options)
        note(r, "chat.why", g_chat != chat::HUB ? (strip ? cs("Turn on the online chat in the chat's options (the gear above) to read and write here.",
                                                              "Activa el chat en línea en las opciones del chat (el engranaje de arriba) para leer y escribir acá.")
                                                        : cs("Turn on the online chat below to read and write here.",
                                                             "Activa el chat en línea abajo para leer y escribir acá."))
                            : !hub_on       ? (strip ? cs("Turn on the hub chat in the chat's options (the gear above) to read and write here.",
                                                          "Activa el chat de la sala en las opciones del chat (el engranaje de arriba) para leer y escribir acá.")
                                                     : cs("Turn on the hub chat below to read and write here.",
                                                          "Activa el chat de la sala abajo para leer y escribir acá."))
                                            : cs("Not in a hub: in the game, go to the Gathering Hall and create or join one.",
                                                 "No estás en una sala: en el juego, ve al Salón de reuniones y crea o únete a una."));
    std::vector<chat::Line> lines = options || (g_chat == chat::FRIEND && g_chat_peer.empty()) ? std::vector<chat::Line>()
                                                                                              : chat::lines(g_chat, g_chat_peer, 30);
    if (!options)
        chat::mark_read(g_chat, g_chat_peer);
    if (lines.empty() && can && !options) note(r, "chat.none", cs("Nothing has been said yet.", "Todavía no se dijo nada."));
    std::vector<std::pair<std::string, std::string>> senders;  // (the people in the lines: id, name)
    for (auto it = lines.rbegin(); it != lines.rend(); ++it) {  // (the newest first: under Say something, in sight)
        const chat::Line &l = *it;
        note(r, "chat.line." + std::to_string(l.serial), chat::line_text(l));
        Row &n = r.back();
        if (!l.system) {
            n.who = l.mine ? std::string(cs("You", "Tú")) : l.name;
            if (g_chat == chat::GLOBAL && !chat::game_title(l.game).empty()) n.who += "  (" + chat::game_title(l.game) + ")";
            n.who_mine = l.mine;
            n.who_ink = l.mine ? 0 : chat::name_ink(l.name);  // (1.0.2: each name its own colour, as beside the button)
        }
        if (chat::share_usable(l)) {  // (1.1: of this game only)
            chat::Line copy = l;
            action(r, "chat.use." + std::to_string(l.serial), cs("Use this key", "Usar esta clave"), [copy]() { chat_use_share(copy); });
        }
        if (!l.mine && !l.system && l.from != chat::my_key()) {
            bool seen = false;
            for (auto &x : senders) seen |= x.first == l.from;
            if (!seen) senders.push_back({l.from, l.name});
        }
    }
    if (chat_alone) {  // (the chat window: the lines alone; the rest in its options, the gear)
        if (pad) action(r, "chat.opts", cs("Chat options", "Opciones del chat"), []() { chat_options_open(); });
        return;
    }
    if (options)  // (the people in the chat's lines: someone to add, mute or block)
        for (const chat::Line &l : chat::lines(g_chat, g_chat_peer, 30))
            if (!l.mine && !l.system && l.from != chat::my_key() &&
                std::none_of(senders.begin(), senders.end(), [&](const std::pair<std::string, std::string> &x) { return x.first == l.from; }))
                senders.push_back({l.from, l.name});
    if (!senders.empty() && g_chat != chat::FRIEND) {
        std::vector<std::string> names;
        for (auto &x : senders) names.push_back(x.second);
        Row row;
        row.id = "chat.people", row.title = cs("Someone in this chat", "Alguien de este chat");
        row.value = fmt("%d", (int)senders.size());
        row.help = cs("Add one of them as a friend, mute them (their lines no longer show here) or block them (nothing of "
                      "theirs reaches you). Only you are affected, on this device.",
                      "Agrega a alguno como amigo, sílencialo (sus líneas ya no se ven acá) o bloquéalo (no te llega nada "
                      "suyo). Solo te afecta a ti, en este dispositivo.");
        row.menu = true;
        Row copy = row;
        row.activate = [copy, names, senders]() {
            choices(copy, names, -1, [senders](int i) {
                if (i < 0 || i >= (int)senders.size()) return;
                const std::string id = senders[i].first, name = senders[i].second;
                const bool key = id.size() == 64;
                std::vector<std::string> what;
                if (key) what.push_back(cs("Add as a friend", "Agregar como amigo"));
                what.push_back(cs("Mute", "Silenciar"));
                what.push_back(cs("Block", "Bloquear"));
                Row who;
                who.id = "chat.people", who.title = name;
                choices(who, what, -1, [id, name, key](int k) {
                    if (!key) k++;
                    if (k == 0) chat::add_friend_key(id, name);
                    else if (k == 1) chat::set_muted(id, name, true);
                    else if (k == 2) chat::set_blocked(id, name, true);
                });
            });
        };
        r.push_back(std::move(row));
    }
    chat_hub_row(r);  // (the two switches, both off as they come)
    chat_status_row(r);
    action(r, "chat.friends", cs("Friends", "Amigos"), []() { push(View::Friends, "friends.code"); });
    {
        int on = 0;
        for (const chat::Person &p : people) on += p.is_friend && p.online;
        r.back().value = fmt("%d %s", on, cs("online", "en línea"));
    }
    chat_invite_row(r);  // (1.1: invite from the chat)
    header(r, "chat.options", cs("Options", "Opciones"));
    add_choice(r, "chat.overlay", cs("Lines over the game", "Líneas sobre el juego"), chat::overlay(),
               {cs("Off", "Apagado"), cs("Hub and friends", "Sala y amigos"), cs("All", "Todos")},
               [](int i) { chat::set_overlay(i); });
    r.back().help = cs("New lines show for 8 seconds beside the chat button, up to four, each chat in its colour (the hub's "
                       "light blue, General green, Global gold, a friend pink) and each player's name in its own. Not yours; "
                       "they go when a menu opens.",
                       "Las líneas nuevas se ven 8 segundos junto al botón del chat, hasta cuatro, cada chat con su color (la "
                       "sala celeste, General verde, Global dorado, un amigo rosa) y el nombre de cada jugador con el suyo. "
                       "Las tuyas no; se van al abrirse un menú.");
#ifdef __ANDROID__
    {
        Row row;
        row.id = "chat.bubble", row.title = cs("Chat button", "Botón del chat");
        bool on = chat::bubble_shown();
        row.toggle = on, row.value = on ? cs("On", "Activo") : cs("Off", "Apagado");
        row.help = cs("A round button over the game while the online chat is on, or the hub chat is on and you are in a hub: "
                      "a tap opens the chat, a drag moves it. The number on it: lines not read yet.",
                      "Un botón redondo sobre el juego mientras el chat en línea está activo, o el chat de la sala está activo "
                      "y estás en una sala: un toque abre el chat, arrastrarlo lo mueve. El número: líneas sin leer.");
        row.activate = []() { chat::set_bubble_shown(!chat::bubble_shown()); };
        row.adjust = [](int d) { chat::set_bubble_shown(d > 0); };
        r.push_back(std::move(row));
        // (1.0.2, the owner's: placed and sized in the editor, as every button, and kept with the control profile)
        action(r, "chat.bubble.place", cs("Move the chat button", "Mover el botón del chat"), []() {
            touch_edit_begin();  // (the editor starts once the menu is closed, as Customize controls and HUD)
            request_back.store(true);
        });
        r.back().help = cs("Customize controls and HUD: drag the chat button where you want it, pinch or use - / + for its size, "
                           "then Save. It is kept with the control profile.",
                           "Personalizar controles y HUD: arrastra el botón del chat adonde quieras, pellizca o usa - / + para su "
                           "tamaño, y Guardar. Queda guardado con el perfil de controles.");
    }
#endif
    {  // (1.0.2: the chat window, a desktop's too - moved by its header and sized by its corner: the menu's place and size again)
        // (1.0.2, after tabarong's floating chat) how solid the window's background, its lines' strips and the field to type
        // in are: 0 to 100 %, in steps of 5; the text always solid. Kept in chat.txt at once
        const struct {
            int which;
            const char *id, *en, *es, *help_en, *help_es;
        } solid[] = {
            {chat::OPACITY_WINDOW, "chat.solid.window", "Window background", "Fondo de la ventana",
             "How solid the chat window's background is. 0 %: the game shows through it; the text stays solid.",
             "Qué tan sólido es el fondo de la ventana del chat. 0 %: el juego se ve a través; el texto queda sólido."},
            {chat::OPACITY_LINES, "chat.solid.lines", "Message background", "Fondo de los mensajes",
             "How solid the dark strip under each message is. 0 %: no strip; the text stays solid.",
             "Qué tan sólida es la tira oscura de cada mensaje. 0 %: sin tira; el texto queda sólido."},
            {chat::OPACITY_FIELD, "chat.solid.field", "Typing field background", "Fondo del campo de escribir",
             "How solid the background of the field you type in is. 0 %: see-through; the text stays solid.",
             "Qué tan sólido es el fondo del campo donde escribes. 0 %: transparente; el texto queda sólido."},
        };
        for (const auto &o : solid) {
            Row row;
            const int which = o.which, now = chat::opacity(which);
            row.id = o.id, row.title = cs(o.en, o.es), row.value = fmt("%d %%", now), row.help = cs(o.help_en, o.help_es);
            row.number = true, row.progress = now / 100.f;
            row.adjust = [which](int d) { chat::set_opacity(which, chat::opacity(which) + d * 5); };
            row.slide = [which](float at) {  // (a drag: chat.txt written only as the value changes)
                const int v = (int)std::lround(at * 20) * 5;
                if (v != chat::opacity(which)) chat::set_opacity(which, v);
            };
            r.push_back(std::move(row));
        }
        action(r, "chat.window.reset", cs("Chat window back in its place", "Ventana del chat a su lugar"), []() { chat::reset_window(); });
        r.back().help = cs("The chat opens in a window of its own: drag its top to move it and its bottom right corner to make "
                           "it larger or smaller. It stays where you leave it. This puts it back as it came.",
                           "El chat se abre en una ventana propia: arrastra su parte de arriba para moverla y su esquina de "
                           "abajo a la derecha para agrandarla o achicarla. Queda donde la dejes. Esto la deja como venía.");
    }
    {
        Row row;
        row.id = "chat.name", row.title = cs("Your name in the chat", "Tu nombre en el chat");
        row.value = chat::own_name().empty() ? chat::name() + cs(" (the hunter's)", " (el del cazador)") : chat::own_name();
        row.help = cs("Empty: your hunter's name. Up to 24 characters.", "Vacío: el nombre de tu cazador. Hasta 24 caracteres.");
        row.activate = []() {
            keyboard(cs("Your name in the chat", "Tu nombre en el chat"), chat::own_name(), 24, [](const std::string &t, std::string &) {
                chat::set_name(t);
                return true;
            });
        };
        r.push_back(std::move(row));
    }
    {
        const std::vector<std::string> def = chat::default_relays(), now = chat::relays();
        const bool custom = now != def;
        std::string list;
        for (const std::string &x : now) list += (list.empty() ? "" : " ") + x;
        add_choice(r, "chat.relays", cs("Relays", "Relés"), custom ? 1 : 0,
                   {cs("The usual ones", "Los de siempre"), custom ? list : std::string(cs("Custom...", "Otros..."))}, [list](int i) {
                       if (i == 0) {
                           chat::set_relays({});
                           return;
                       }
                       keyboard(cs("Relays", "Relés"), list, 600, [](const std::string &t, std::string &error) {
                           std::vector<std::string> v;
                           size_t a = 0;
                           while (a < t.size()) {
                               size_t b = t.find_first_of(" ,", a);
                               std::string x = t.substr(a, b == std::string::npos ? std::string::npos : b - a);
                               if (!x.empty() && x.rfind("wss://", 0) != 0) x = "wss://" + x;
                               if (x.size() > 6) v.push_back(x);
                               if (b == std::string::npos) break;
                               a = b + 1;
                           }
                           if (v.empty()) {
                               error = cs("Type one or more relays, as wss://relay.example.org, separated by spaces.",
                                          "Escribe uno o más relés, como wss://relay.example.org, separados por espacios.");
                               return false;
                           }
                           chat::set_relays(v);
                           return true;
                       });
                   });
        r.back().help = std::string(cs("The Nostr relays the online chat goes through. The usual ones: ", "Los relés de Nostr por los que va el chat en línea. Los de siempre: ")) +
                        "relay.damus.io, nos.lol, relay.primal.net. " +
                        cs("Everyone you want to talk to needs at least one relay in common with you.",
                           "Todos con los que quieras hablar necesitan al menos un relé en común contigo.");
    }
    note(r, "chat.credit", cs("Chat and room keys after the designs of tabarong.", "Chat y claves de sala según los diseños de tabarong."));
}
// (1.0.2) Say something in the chat window with the phone's keyboard up (chat_typing): the chat's lines under the text,
// Send and Keys (touch_panel draws them in the window's first row), the newest first, as on the chat page
void chat_typing_rows(std::vector<Row> &r) {
    std::vector<chat::Line> lines = chat::lines(g_chat, g_chat_peer, 30);
    chat::mark_read(g_chat, g_chat_peer);
    for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
        const chat::Line &l = *it;
        note(r, "chat.line." + std::to_string(l.serial), chat::line_text(l));
        Row &n = r.back();
        if (!l.system) {
            n.who = l.mine ? std::string(cs("You", "Tú")) : l.name;
            if (g_chat == chat::GLOBAL && !chat::game_title(l.game).empty()) n.who += "  (" + chat::game_title(l.game) + ")";
            n.who_mine = l.mine;
            n.who_ink = l.mine ? 0 : chat::name_ink(l.name);
        }
    }
}
// The friends page: your code (a tap copies it), add one by code, the requests, the friends (a tap: talk, share the key,
// mute, block, remove), the muted and blocked
void friends_page_rows(std::vector<Row> &r) {
    cs("", "");
    chat_status_row(r);
    {
        Row row;
        row.id = "friends.code", row.title = cs("Your friend code", "Tu código de amigo");
        row.value = chat::my_code();
        row.help = cs("Give it to a friend: they add you with it while you are both online. A tap copies it. It is made on "
                      "this device: deleting the app makes a new one.",
                      "Dáselo a un amigo: te agrega con él mientras los dos están en línea. Un toque lo copia. Se crea en este "
                      "dispositivo: borrar la app crea otro.");
        row.activate = []() {
            const std::string c = chat::my_code();
            if (SDL_SetClipboardText(c.c_str())) overlay_notice(cs("Friend code", "Código de amigo"), (c + cs(": copied.", ": copiado.")).c_str());
        };
        r.push_back(std::move(row));
    }
    action(r, "friends.add", cs("Add a friend", "Agregar un amigo"), []() {
        keyboard(cs("Their friend code", "Su código de amigo"), "", 20, [](const std::string &typed, std::string &error) {
            std::string why;
            if (chat::add_friend(typed, &why)) return true;
            error = chat::explain(why);
            return false;
        });
    });
    r.back().help = cs("Type their code (XXXX-XXXX-XXXX). They are found as soon as both of you are online, and get your "
                       "request; you can talk privately once they add you back.",
                       "Escribe su código (XXXX-XXXX-XXXX). Se lo encuentra apenas los dos estén en línea, y le llega tu "
                       "solicitud; pueden hablar en privado cuando te agregue también.");
    std::vector<chat::Person> people = chat::people();
    bool any = false;
    for (const chat::Person &p : people) {
        if (!p.request || p.is_friend || p.blocked) continue;
        if (!any) header(r, "friends.requests", cs("Requests", "Solicitudes"));
        any = true;
        Row row;
        row.id = "friends.req." + p.id, row.title = p.name, row.value = cs("wants to be your friend", "quiere ser tu amigo");
        row.menu = true;
        Row copy = row;
        const std::string id = p.id, name = p.name;
        row.activate = [copy, id, name]() {
            choices(copy, {cs("Accept", "Aceptar"), cs("Ignore", "Ignorar"), cs("Block", "Bloquear")}, -1, [id, name](int k) {
                if (k == 0) chat::accept(id);
                else if (k == 1) chat::remove(id);
                else chat::set_blocked(id, name, true);
            });
        };
        r.push_back(std::move(row));
    }
    header(r, "friends.list", cs("Friends", "Amigos"));
    any = false;
    for (const chat::Person &p : people) {
        if (!p.is_friend && !p.pending) continue;
        any = true;
        Row row;
        row.id = "friends.f." + (p.pending ? p.code : p.id);
        row.title = p.pending ? chat::t("Code ", "Código ") + chatc::show_code(p.code) : p.name.empty() ? chatc::show_code(p.code) : p.name;
        if (p.pending) row.value = cs("looking for them...", "buscándolo...");
        else if (!p.mutual) row.value = cs("waiting for them to add you", "esperando que te agregue");
        else if (p.online) row.value = p.in_hub ? cs("online, in a hub", "en línea, en una sala") : cs("online", "en línea");
        else row.value = p.seen ? std::string(cs("seen ", "visto ")) + chat::ago(p.seen) : std::string(cs("offline", "desconectado"));
        if (p.online && p.mutual && !chat::game_title(p.game).empty()) row.value += " (" + chat::game_title(p.game) + ")";
        row.help = std::string(cs("Friend code: ", "Código de amigo: ")) + chatc::show_code(p.code);
        row.menu = true;
        Row copy = row;
        const chat::Person q = p;
        row.activate = [copy, q]() {
            std::vector<std::string> what;
            std::vector<int> act;
            if (q.is_friend && q.mutual) what.push_back(cs("Talk", "Hablar")), act.push_back(0);
            if (q.is_friend && q.mutual && q.online && *s.draft.ldn_key) what.push_back(cs("Send my matchmaking key", "Mandar mi clave de emparejamiento")), act.push_back(1);
            if (!q.pending) what.push_back(q.muted ? cs("Unmute", "Quitar silencio") : cs("Mute", "Silenciar")), act.push_back(2);
            if (!q.pending) what.push_back(cs("Block", "Bloquear")), act.push_back(3);
            what.push_back(cs("Remove", "Quitar")), act.push_back(4);
            choices(copy, what, -1, [q, act](int k) {
                if (k < 0 || k >= (int)act.size()) return;
                std::string why;
                switch (act[k]) {
                case 0: chat_open(chat::FRIEND, q.id); break;
                case 1:
                    if (!chat::share(chat::FRIEND, q.id, chat::SHARE_KEY, chat_server_name(), s.draft.ldn_key, &why)) s.error = chat::explain(why);
                    else chat_open(chat::FRIEND, q.id);
                    break;
                case 2: chat::set_muted(q.id, q.name, !q.muted); break;
                case 3: chat::set_blocked(q.id, q.name, true); break;
                default: chat::remove(q.pending ? "code:" + q.code : q.id); break;
                }
            });
        };
        r.push_back(std::move(row));
    }
    if (!any) note(r, "friends.none", cs("No friends yet: add one with their code.", "Todavía no tienes amigos: agrega uno con su código."));
    any = false;
    for (const chat::Person &p : people) {
        if (!p.muted && !p.blocked) continue;
        if (!any) header(r, "friends.quiet", cs("Muted and blocked", "Silenciados y bloqueados"));
        any = true;
        Row row;
        row.id = "friends.q." + p.id, row.title = p.name.empty() ? p.id.substr(0, 12) : p.name;
        row.value = p.blocked ? cs("blocked", "bloqueado") : cs("muted", "silenciado");
        row.help = cs("A tap lets them back. Only you are affected, on this device.", "Un toque lo deja volver. Solo te afecta a ti, en este dispositivo.");
        const std::string id = p.id, name = p.name;
        const bool blocked = p.blocked;
        row.activate = [id, name, blocked]() {
            if (blocked) chat::set_blocked(id, name, false);
            chat::set_muted(id, name, false);
        };
        r.push_back(std::move(row));
    }
}
// Multiplayer's rows: the chat and the friends, each a page of its own
void chat_entry_rows(std::vector<Row> &r) {
    header(r, "chat.header", cs("Chat and friends", "Chat y amigos"));
    int unread = 0;
    for (int c = 0; c < chat::CHANNELS; c++) unread += chat::unread(c);
    action(r, "chat.open", cs("Chat", "Chat"), []() { push(View::Chat, "chat.say"); });
    int up = 0, total = 0;
    chat::Status st = chat::status(&up, &total);
    r.back().value = (unread ? fmt("%d %s - ", unread, cs("unread", "sin leer")) : std::string()) + chat::chat_state_text(st, up, total);
    r.back().help = cs("Talk with the hub you are in, with every player of the ports (Global) or of this game (General), and "
                       "with your friends. Off until you turn on the hub chat or the online chat there; until then nothing "
                       "of the chat shows over the game.",
                       "Habla con la sala en la que estás, con todos los jugadores de los ports (Global) o de este juego "
                       "(General), y con tus amigos. Apagado hasta que actives ahí el chat de la sala o el chat en línea; "
                       "hasta entonces no se ve nada del chat sobre el juego.");
    action(r, "friends.open", cs("Friends", "Amigos"), []() { push(View::Friends, "friends.code"); });
    int on = 0, requests = 0;
    for (const chat::Person &p : chat::people()) on += p.is_friend && p.online, requests += p.request && !p.is_friend && !p.blocked;
    r.back().value = (requests ? fmt("%d %s - ", requests, cs("requests", "solicitudes")) : std::string()) + fmt("%d %s", on, cs("online", "en línea"));
    r.back().help = cs("Your friend code, adding friends, and who you muted or blocked.", "Tu código de amigo, agregar amigos, y a quién silenciaste o bloqueaste.");
}
