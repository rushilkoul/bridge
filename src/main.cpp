#include <ncurses.h>
#include <string>
#include <vector>
#include <thread>
#include <iostream>
#include <term.h>
#include "net/peer.hpp"

static const int SIDEBAR_W = 28;
static const int KEY_SHIFT_ENTER = KEY_MAX + 1;

struct Windows {
    WINDOW* header;
    WINDOW* sidebar;
    WINDOW* messages;
    WINDOW* input;
    int rows, cols;
};

static Windows create_windows(int rows, int cols) {
    Windows w;
    w.rows = rows;
    w.cols = cols;

    int main_h     = rows - 6;
    int msg_w      = cols - SIDEBAR_W - 1;

    w.header   = newwin(2,    cols,    0,          0);
    w.sidebar  = newwin(main_h, SIDEBAR_W, 2,      0);
    w.messages = newwin(main_h, msg_w,  2,          SIDEBAR_W + 1);
    w.input    = newwin(4,    cols,    rows - 4,   0);

    // apparently this fixes escape sequences. 
    // also probably use arrow keys to switch between peers
    // named constants like KEY_UP and KEY_DOWN are exposed
    // ....also i have no idea if this even works.
    keypad(w.input, TRUE);

    return w;
}

static void destroy_windows(Windows& w) {
    delwin(w.header);
    delwin(w.sidebar);
    delwin(w.messages);
    delwin(w.input);
}

static void draw_header(WINDOW* win, const std::string& my_name, int cols) {
    werase(win);

    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 0, 0, "BRIDGE v0.1");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);

    std::string login = "Logged in as " + my_name;
    int lpos = cols - (int)login.size();
    if (lpos < 0) lpos = 0;
    wattron(win, COLOR_PAIR(3) | A_DIM);
    mvwprintw(win, 0, lpos, "%s", login.c_str());
    wattroff(win, COLOR_PAIR(3) | A_DIM);

    wmove(win, 1, 0);
    for (int i = 0; i < cols; i++) waddch(win, '-');

    wrefresh(win);
}

static void draw_sidebar(WINDOW* win, int local_port, const std::vector<RemotePeer>& discovered, int max_rows, int selected_idx)
{
    werase(win);

    int h, w;
    getmaxyx(win, h, w);
    for (int r = 0; r < h; r++) {
        wattron(win, COLOR_PAIR(3));
        mvwaddch(win, r, w - 1, ACS_VLINE);
        wattroff(win, COLOR_PAIR(3));
    }

    wattron(win, A_BOLD);
    mvwprintw(win, 0, 1, "Port:");
    wattroff(win, A_BOLD);

    wattron(win, COLOR_PAIR(2));
    mvwprintw(win, 0, 7, "%d", local_port);
    wattroff(win, COLOR_PAIR(2));

    wattron(win, A_BOLD);
    mvwprintw(win, 2, 1, "Connections");
    wattroff(win, A_BOLD);

    for (size_t i = 0; i < discovered.size(); i++) {
        int row = 3 + (int)i;
        if (row >= max_rows - 2) break;
        
        if ((int)i == selected_idx) {
            wattron(win, COLOR_PAIR(2) | A_BOLD | A_REVERSE);
        } else {
            wattron(win, COLOR_PAIR(4));
        }
        mvwprintw(win, row, 2, "%s", discovered[i].name.c_str());
        wattroff(win, COLOR_PAIR(4) | COLOR_PAIR(2) | A_BOLD | A_REVERSE);
    }

    wrefresh(win);
}

static void draw_messages(WINDOW* win, const std::vector<Message>& msgs, const std::string& current_peer, const std::string& my_name) {
    werase(win);

    int h, w;
    getmaxyx(win, h, w);
    (void)w;

    std::vector<const Message*> filtered_msgs;
    for (const auto& m : msgs) {
        if (m.peer_name == current_peer) {
            filtered_msgs.push_back(&m);
        }
    }

    int visible = h;
    int start   = (int)filtered_msgs.size() > visible
                  ? (int)filtered_msgs.size() - visible : 0;

    for (int i = start; i < (int)filtered_msgs.size(); i++) {
        int row = i - start;
        const auto& m = *filtered_msgs[i];

        std::string display_name = (m.sender == my_name) ? "You" : m.sender;
        int color = (m.sender == my_name) ? COLOR_PAIR(4) : COLOR_PAIR(1);

        wattron(win, color | A_BOLD);
        mvwprintw(win, row, 0, "%s: ", display_name.c_str());
        wattroff(win, color | A_BOLD);

        wprintw(win, "%s", m.text.c_str());
    }

    wrefresh(win);
}

static int find_connection_index(const std::vector<Connection>& conns, const std::string& peer_name) {
    for (int i = 0; i < (int)conns.size(); i++) {
        if (conns[i].name == peer_name) return i;
    }
    return -1;
}

static void draw_input(WINDOW* win, const std::string& buf, int cols) {
    werase(win);

    wmove(win, 0, 0);
    for (int i = 0; i < cols; i++) waddch(win, '-');

    wattron(win, COLOR_PAIR(4) | A_BOLD);
    mvwprintw(win, 1, 0, "You: ");
    wattroff(win, COLOR_PAIR(4) | A_BOLD);

    wprintw(win, "%s", buf.c_str());

    wrefresh(win);
}

static bool is_newline_input(int ch) {
    // Ctrl+N is a fallback for terminals that do not support modified keys.
    return ch == KEY_SHIFT_ENTER || ch == 14;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: bridge <local_port>\n");
        return 1;
    }

    int local_port = std::stoi(argv[1]);
    system("clear");

    printf("Enter display name: ");
    fflush(stdout);
    std::string my_name;
    std::getline(std::cin, my_name);

    // ncurses init
    initscr();
    // Ask terminals that support the Kitty keyboard protocol to distinguish
    // Shift+Enter from Enter, and teach ncurses the resulting CSI-u sequence.
    define_key("\033[13;2u", KEY_SHIFT_ENTER);       // Kitty keyboard protocol
    define_key("\033[27;2;13~", KEY_SHIFT_ENTER);    // xterm modifyOtherKeys
    putp("\033[>1u");
    putp("\033[>4;2m");
    cbreak();
    noecho();
    curs_set(1);
    start_color();
    use_default_colors();
    refresh();

    init_pair(1, COLOR_GREEN,  -1);
    init_pair(2, COLOR_YELLOW, -1);
    init_pair(3, COLOR_WHITE,  -1);
    init_pair(4, COLOR_CYAN,   -1);

    int rows, cols;

    getmaxyx(stdscr, rows, cols);
    Windows wins = create_windows(rows, cols);
    wmove(wins.input, 1, 5);  // first input row, after "You: "
    wrefresh(wins.input);  


    // actual peer setup
    Peer p(local_port, my_name);

    p.start();

    std::string input_buf;
    std::mutex  input_mutex;
    std::mutex  peer_idx_mutex;
    int selected_peer_idx = -1; 
    int current_connection_idx = -1;  // (-1 means not connected)

    wtimeout(wins.input, -1);

    // Lambda to select and connect to a peer
    auto select_peer_and_connect = [&](int peer_idx) {
        std::lock_guard<std::mutex> lk(peer_idx_mutex);
        auto discovered = p.get_discovered_peers();
        if (peer_idx >= 0 && peer_idx < (int)discovered.size()) {
            auto selected_peer = discovered[peer_idx];
            auto conns = p.get_connections();
            int target_connection_idx = find_connection_index(conns, selected_peer.name);

            if (target_connection_idx < 0) {
                p.connect(selected_peer);
                conns = p.get_connections();
                target_connection_idx = find_connection_index(conns, selected_peer.name);
            }

            if (target_connection_idx >= 0) {
                int prev_connection_idx = current_connection_idx;
                current_connection_idx = target_connection_idx;
                
                std::lock_guard<std::mutex> lk2(input_mutex);
                if (current_connection_idx != prev_connection_idx) {
                    input_buf.clear();
                }
            }
        }
    };

    std::thread input_thread([&]() {
        while (true) {
            int ch = wgetch(wins.input);

            if (ch == KEY_UP) {
                {
                    std::lock_guard<std::mutex> lk(peer_idx_mutex);
                    auto discovered = p.get_discovered_peers();
                    if (selected_peer_idx > 0) {
                        selected_peer_idx--;
                    } else if (!discovered.empty()) {
                        selected_peer_idx = discovered.size() - 1;
                    }
                }
                select_peer_and_connect(selected_peer_idx);
            } else if (ch == KEY_DOWN) {
                {
                    std::lock_guard<std::mutex> lk(peer_idx_mutex);
                    auto discovered = p.get_discovered_peers();
                    if ((int)discovered.size() > 0 && selected_peer_idx < (int)discovered.size() - 1) {
                        selected_peer_idx++;
                    } else if (!discovered.empty()) {
                        selected_peer_idx = 0;
                    }
                }
                select_peer_and_connect(selected_peer_idx);
            } else if (is_newline_input(ch)) {
                std::lock_guard<std::mutex> lk(input_mutex);
                input_buf += '\n';
            } else if (ch == '\n' || ch == KEY_ENTER || ch == '\r') {
                std::lock_guard<std::mutex> lk(input_mutex);
                if (!input_buf.empty()) {
                    p.send_to(current_connection_idx, input_buf);
                    input_buf.clear();
                }
            } else if (ch == KEY_BACKSPACE || ch == 127 || ch == '\b') {
                std::lock_guard<std::mutex> lk(input_mutex);
                if (!input_buf.empty())
                    input_buf.pop_back();
            } else if (ch >= 32 && ch < 127) {
                std::lock_guard<std::mutex> lk(input_mutex);
                input_buf += (char)ch;
            }

            // probably a bad way to do this, but redraw input on every keypress. 
            // i cannot figure out a better method; spent hours on just this. but anyway:
            {
                std::lock_guard<std::mutex> lk(input_mutex);
                draw_input(wins.input, input_buf, wins.cols);
            }
        }
    });
    input_thread.detach();


    while (true) {
        // resize check
        int nr, nc;
        getmaxyx(stdscr, nr, nc);
        if (nr != wins.rows || nc != wins.cols) {
            destroy_windows(wins);
            wins = create_windows(nr, nc);
            clear();
            refresh();
        }

        {
            std::lock_guard<std::mutex> lk(peer_idx_mutex);
            draw_header(wins.header, my_name, wins.cols);
            draw_sidebar(wins.sidebar, local_port, p.get_discovered_peers(), wins.rows, selected_peer_idx);
        }
        
        std::string current_peer_name;
        {
            std::lock_guard<std::mutex> lk(peer_idx_mutex);
            auto discovered = p.get_discovered_peers();
            if (current_connection_idx >= 0) {
                auto conns = p.get_connections();
                if (current_connection_idx < (int)conns.size()) {
                    current_peer_name = conns[current_connection_idx].name;
                }
            }
        }
        
        draw_messages(wins.messages, p.get_messages(), current_peer_name, my_name);

        {
            std::lock_guard<std::mutex> lk(input_mutex);
            draw_input(wins.input, input_buf, wins.cols);
        }

        napms(100); // 100ms sleep
    }

    putp("\033[<u");
    putp("\033[>4m");
    endwin();
    return 0;
}
