// #10
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define EMPTY 0
#define PAWN 1
#define KNIGHT 2
#define BISHOP 3
#define ROOK 4
#define QUEEN 5
#define KING 6
#define WHITE 1
#define BLACK -1
#define MAX_MOVES 256
#define MAX_HISTORY 1024
#define MATE_SCORE 100000
#define INF_SCORE 1000000
#define FLAG_EN_PASSANT 1
#define FLAG_CASTLE_KING 2
#define FLAG_CASTLE_QUEEN 4
#define FLAG_DOUBLE_PUSH 8
#define CASTLE_WHITE_KING 1
#define CASTLE_WHITE_QUEEN 2
#define CASTLE_BLACK_KING 4
#define CASTLE_BLACK_QUEEN 8

typedef struct {
    int board[64];
    int side;
    int castling;
    int en_passant;
    int halfmove;
    int fullmove;
} Position;

static const int piece_value[7] = {0, 100, 320, 330, 500, 900, 20000};

static const int pawn_table[64] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
    5, 5, 10, 25, 25, 10, 5, 5,
    0, 0, 0, 20, 20, 0, 0, 0,
    5, -5, -10, 0, 0, -10, -5, 5,
    5, 10, 10, -20, -20, 10, 10, 5,
    0, 0, 0, 0, 0, 0, 0, 0
};

static const int knight_table[64] = {
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20, 0, 0, 0, 0, -20, -40,
    -30, 0, 10, 15, 15, 10, 0, -30,
    -30, 5, 15, 20, 20, 15, 5, -30,
    -30, 0, 15, 20, 20, 15, 0, -30,
    -30, 5, 10, 15, 15, 10, 5, -30,
    -40, -20, 0, 5, 5, 0, -20, -40,
    -50, -40, -30, -30, -30, -30, -40, -50
};

static const int bishop_table[64] = {
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 10, 10, 5, 0, -10,
    -10, 5, 5, 10, 10, 5, 5, -10,
    -10, 0, 10, 10, 10, 10, 0, -10,
    -10, 10, 10, 10, 10, 10, 10, -10,
    -10, 5, 0, 0, 0, 0, 5, -10,
    -20, -10, -10, -10, -10, -10, -10, -20
};

static const int rook_table[64] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    5, 10, 10, 10, 10, 10, 10, 5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    -5, 0, 0, 0, 0, 0, 0, -5,
    0, 0, 0, 5, 5, 0, 0, 0
};

static const int queen_table[64] = {
    -20, -10, -10, -5, -5, -10, -10, -20,
    -10, 0, 0, 0, 0, 0, 0, -10,
    -10, 0, 5, 5, 5, 5, 0, -10,
    -5, 0, 5, 5, 5, 5, 0, -5,
    0, 0, 5, 5, 5, 5, 0, 0,
    -10, 5, 5, 5, 5, 5, 0, -10,
    -10, 0, 5, 0, 0, 0, 0, -10,
    -20, -10, -10, -5, -5, -10, -10, -20
};

static const int king_table[64] = {
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -20, -30, -30, -40, -40, -30, -30, -20,
    -10, -20, -20, -20, -20, -20, -20, -10,
    20, 20, 0, 0, 0, 0, 20, 20,
    20, 30, 10, 0, 0, 10, 30, 20
};

static long long search_nodes;

static int make_square(int file, int rank) {
    return rank * 8 + file;
}

static int file_of(int square) {
    return square % 8;
}

static int rank_of(int square) {
    return square / 8;
}

static int piece_type(int piece) {
    return piece < 0 ? -piece : piece;
}

static int piece_color(int piece) {
    if (piece > 0) {
        return WHITE;
    }
    if (piece < 0) {
        return BLACK;
    }
    return 0;
}

static int encode_move(int from, int to, int promotion, int flags) {
    return from | (to << 6) | (promotion << 12) | (flags << 15);
}

static int move_from(int move) {
    return move & 63;
}

static int move_to(int move) {
    return (move >> 6) & 63;
}

static int move_promotion(int move) {
    return (move >> 12) & 7;
}

static int move_flags(int move) {
    return (move >> 15) & 15;
}

static void setup_start_position(Position *pos) {
    static const int back_rank[8] = {ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK};
    int i;
    for (i = 0; i < 64; i++) {
        pos->board[i] = EMPTY;
    }
    for (i = 0; i < 8; i++) {
        pos->board[make_square(i, 0)] = back_rank[i];
        pos->board[make_square(i, 1)] = PAWN;
        pos->board[make_square(i, 6)] = -PAWN;
        pos->board[make_square(i, 7)] = -back_rank[i];
    }
    pos->side = WHITE;
    pos->castling = CASTLE_WHITE_KING | CASTLE_WHITE_QUEEN | CASTLE_BLACK_KING | CASTLE_BLACK_QUEEN;
    pos->en_passant = -1;
    pos->halfmove = 0;
    pos->fullmove = 1;
}

static int find_king(const Position *pos, int color) {
    int i;
    for (i = 0; i < 64; i++) {
        if (pos->board[i] == color * KING) {
            return i;
        }
    }
    return -1;
}

static int is_square_attacked(const Position *pos, int square, int by) {
    static const int knight_offsets[8][2] = {
        {1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}
    };
    static const int king_offsets[8][2] = {
        {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}
    };
    static const int rook_dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    static const int bishop_dirs[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    int file = file_of(square);
    int rank = rank_of(square);
    int i;
    int pawn_rank = rank - by;
    if (pawn_rank >= 0 && pawn_rank < 8) {
        if (file > 0 && pos->board[make_square(file - 1, pawn_rank)] == by * PAWN) {
            return 1;
        }
        if (file < 7 && pos->board[make_square(file + 1, pawn_rank)] == by * PAWN) {
            return 1;
        }
    }
    for (i = 0; i < 8; i++) {
        int f = file + knight_offsets[i][0];
        int r = rank + knight_offsets[i][1];
        if (f >= 0 && f < 8 && r >= 0 && r < 8) {
            if (pos->board[make_square(f, r)] == by * KNIGHT) {
                return 1;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        int f = file + king_offsets[i][0];
        int r = rank + king_offsets[i][1];
        if (f >= 0 && f < 8 && r >= 0 && r < 8) {
            if (pos->board[make_square(f, r)] == by * KING) {
                return 1;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        int f = file;
        int r = rank;
        for (;;) {
            int piece;
            f += rook_dirs[i][0];
            r += rook_dirs[i][1];
            if (f < 0 || f > 7 || r < 0 || r > 7) {
                break;
            }
            piece = pos->board[make_square(f, r)];
            if (piece != EMPTY) {
                if (piece == by * ROOK || piece == by * QUEEN) {
                    return 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        int f = file;
        int r = rank;
        for (;;) {
            int piece;
            f += bishop_dirs[i][0];
            r += bishop_dirs[i][1];
            if (f < 0 || f > 7 || r < 0 || r > 7) {
                break;
            }
            piece = pos->board[make_square(f, r)];
            if (piece != EMPTY) {
                if (piece == by * BISHOP || piece == by * QUEEN) {
                    return 1;
                }
                break;
            }
        }
    }
    return 0;
}

static int in_check(const Position *pos, int color) {
    int king = find_king(pos, color);
    if (king < 0) {
        return 0;
    }
    return is_square_attacked(pos, king, -color);
}

static void add_move(int *moves, int *count, int from, int to, int promotion, int flags) {
    if (*count < MAX_MOVES) {
        moves[*count] = encode_move(from, to, promotion, flags);
        (*count)++;
    }
}

static void add_pawn_move(int *moves, int *count, int from, int to, int flags, int promotion_rank) {
    if (rank_of(to) == promotion_rank) {
        add_move(moves, count, from, to, QUEEN, flags);
        add_move(moves, count, from, to, ROOK, flags);
        add_move(moves, count, from, to, BISHOP, flags);
        add_move(moves, count, from, to, KNIGHT, flags);
    } else {
        add_move(moves, count, from, to, 0, flags);
    }
}

static int generate_pseudo_moves(const Position *pos, int *moves) {
    static const int knight_offsets[8][2] = {
        {1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}
    };
    static const int king_offsets[8][2] = {
        {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}
    };
    static const int rook_dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    static const int bishop_dirs[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
    int count = 0;
    int square;
    for (square = 0; square < 64; square++) {
        int piece = pos->board[square];
        int type;
        int file;
        int rank;
        int i;
        if (piece == EMPTY || piece_color(piece) != pos->side) {
            continue;
        }
        type = piece_type(piece);
        file = file_of(square);
        rank = rank_of(square);
        if (type == PAWN) {
            int dir = pos->side;
            int start_rank = pos->side == WHITE ? 1 : 6;
            int promotion_rank = pos->side == WHITE ? 7 : 0;
            int one_rank = rank + dir;
            if (one_rank >= 0 && one_rank < 8) {
                int one = make_square(file, one_rank);
                if (pos->board[one] == EMPTY) {
                    add_pawn_move(moves, &count, square, one, 0, promotion_rank);
                    if (rank == start_rank) {
                        int two = make_square(file, rank + 2 * dir);
                        if (pos->board[two] == EMPTY) {
                            add_move(moves, &count, square, two, 0, FLAG_DOUBLE_PUSH);
                        }
                    }
                }
                for (i = -1; i <= 1; i += 2) {
                    int capture_file = file + i;
                    int target;
                    int captured;
                    if (capture_file < 0 || capture_file > 7) {
                        continue;
                    }
                    target = make_square(capture_file, one_rank);
                    captured = pos->board[target];
                    if (captured != EMPTY && piece_color(captured) == -pos->side) {
                        add_pawn_move(moves, &count, square, target, 0, promotion_rank);
                    } else if (target == pos->en_passant) {
                        add_move(moves, &count, square, target, 0, FLAG_EN_PASSANT);
                    }
                }
            }
        } else if (type == KNIGHT || type == KING) {
            const int (*offsets)[2] = type == KNIGHT ? knight_offsets : king_offsets;
            for (i = 0; i < 8; i++) {
                int f = file + offsets[i][0];
                int r = rank + offsets[i][1];
                int target;
                int captured;
                if (f < 0 || f > 7 || r < 0 || r > 7) {
                    continue;
                }
                target = make_square(f, r);
                captured = pos->board[target];
                if (captured == EMPTY || piece_color(captured) == -pos->side) {
                    add_move(moves, &count, square, target, 0, 0);
                }
            }
            if (type == KING) {
                int home_rank = pos->side == WHITE ? 0 : 7;
                int king_side = pos->side == WHITE ? CASTLE_WHITE_KING : CASTLE_BLACK_KING;
                int queen_side = pos->side == WHITE ? CASTLE_WHITE_QUEEN : CASTLE_BLACK_QUEEN;
                int enemy = -pos->side;
                if (square == make_square(4, home_rank) && !is_square_attacked(pos, square, enemy)) {
                    if ((pos->castling & king_side) &&
                        pos->board[make_square(5, home_rank)] == EMPTY &&
                        pos->board[make_square(6, home_rank)] == EMPTY &&
                        pos->board[make_square(7, home_rank)] == pos->side * ROOK &&
                        !is_square_attacked(pos, make_square(5, home_rank), enemy) &&
                        !is_square_attacked(pos, make_square(6, home_rank), enemy)) {
                        add_move(moves, &count, square, make_square(6, home_rank), 0, FLAG_CASTLE_KING);
                    }
                    if ((pos->castling & queen_side) &&
                        pos->board[make_square(3, home_rank)] == EMPTY &&
                        pos->board[make_square(2, home_rank)] == EMPTY &&
                        pos->board[make_square(1, home_rank)] == EMPTY &&
                        pos->board[make_square(0, home_rank)] == pos->side * ROOK &&
                        !is_square_attacked(pos, make_square(3, home_rank), enemy) &&
                        !is_square_attacked(pos, make_square(2, home_rank), enemy)) {
                        add_move(moves, &count, square, make_square(2, home_rank), 0, FLAG_CASTLE_QUEEN);
                    }
                }
            }
        } else {
            int dir_count = 0;
            const int (*dirs)[2] = rook_dirs;
            int pass;
            for (pass = 0; pass < 2; pass++) {
                if (pass == 0) {
                    if (type == BISHOP) {
                        continue;
                    }
                    dirs = rook_dirs;
                    dir_count = 4;
                } else {
                    if (type == ROOK) {
                        continue;
                    }
                    dirs = bishop_dirs;
                    dir_count = 4;
                }
                for (i = 0; i < dir_count; i++) {
                    int f = file;
                    int r = rank;
                    for (;;) {
                        int target;
                        int captured;
                        f += dirs[i][0];
                        r += dirs[i][1];
                        if (f < 0 || f > 7 || r < 0 || r > 7) {
                            break;
                        }
                        target = make_square(f, r);
                        captured = pos->board[target];
                        if (captured == EMPTY) {
                            add_move(moves, &count, square, target, 0, 0);
                        } else {
                            if (piece_color(captured) == -pos->side) {
                                add_move(moves, &count, square, target, 0, 0);
                            }
                            break;
                        }
                    }
                }
            }
        }
    }
    return count;
}

static void apply_move(Position *pos, int move) {
    int from = move_from(move);
    int to = move_to(move);
    int promotion = move_promotion(move);
    int flags = move_flags(move);
    int piece = pos->board[from];
    int captured = pos->board[to];
    int type = piece_type(piece);
    if (flags & FLAG_EN_PASSANT) {
        int captured_square = make_square(file_of(to), rank_of(from));
        captured = pos->board[captured_square];
        pos->board[captured_square] = EMPTY;
    }
    pos->board[to] = promotion ? pos->side * promotion : piece;
    pos->board[from] = EMPTY;
    if (flags & FLAG_CASTLE_KING) {
        int rank = rank_of(from);
        pos->board[make_square(5, rank)] = pos->board[make_square(7, rank)];
        pos->board[make_square(7, rank)] = EMPTY;
    }
    if (flags & FLAG_CASTLE_QUEEN) {
        int rank = rank_of(from);
        pos->board[make_square(3, rank)] = pos->board[make_square(0, rank)];
        pos->board[make_square(0, rank)] = EMPTY;
    }
    if (type == KING) {
        if (pos->side == WHITE) {
            pos->castling &= ~(CASTLE_WHITE_KING | CASTLE_WHITE_QUEEN);
        } else {
            pos->castling &= ~(CASTLE_BLACK_KING | CASTLE_BLACK_QUEEN);
        }
    }
    if (from == make_square(0, 0) || to == make_square(0, 0)) {
        pos->castling &= ~CASTLE_WHITE_QUEEN;
    }
    if (from == make_square(7, 0) || to == make_square(7, 0)) {
        pos->castling &= ~CASTLE_WHITE_KING;
    }
    if (from == make_square(0, 7) || to == make_square(0, 7)) {
        pos->castling &= ~CASTLE_BLACK_QUEEN;
    }
    if (from == make_square(7, 7) || to == make_square(7, 7)) {
        pos->castling &= ~CASTLE_BLACK_KING;
    }
    pos->en_passant = -1;
    if (flags & FLAG_DOUBLE_PUSH) {
        pos->en_passant = make_square(file_of(from), rank_of(from) + pos->side);
    }
    if (type == PAWN || captured != EMPTY) {
        pos->halfmove = 0;
    } else {
        pos->halfmove++;
    }
    if (pos->side == BLACK) {
        pos->fullmove++;
    }
    pos->side = -pos->side;
}

static int generate_legal_moves(const Position *pos, int *moves) {
    int pseudo[MAX_MOVES];
    int pseudo_count = generate_pseudo_moves(pos, pseudo);
    int count = 0;
    int i;
    for (i = 0; i < pseudo_count; i++) {
        Position next = *pos;
        apply_move(&next, pseudo[i]);
        if (!in_check(&next, pos->side)) {
            moves[count] = pseudo[i];
            count++;
        }
    }
    return count;
}

static long long perft(Position *pos, int depth) {
    int moves[MAX_MOVES];
    int count;
    int i;
    long long nodes = 0;
    if (depth == 0) {
        return 1;
    }
    count = generate_legal_moves(pos, moves);
    if (depth == 1) {
        return count;
    }
    for (i = 0; i < count; i++) {
        Position next = *pos;
        apply_move(&next, moves[i]);
        nodes += perft(&next, depth - 1);
    }
    return nodes;
}

static int square_table_value(int type, int square, int color) {
    const int *table = pawn_table;
    int file = file_of(square);
    int rank = rank_of(square);
    int index;
    if (type == KNIGHT) {
        table = knight_table;
    } else if (type == BISHOP) {
        table = bishop_table;
    } else if (type == ROOK) {
        table = rook_table;
    } else if (type == QUEEN) {
        table = queen_table;
    } else if (type == KING) {
        table = king_table;
    }
    if (color == WHITE) {
        index = (7 - rank) * 8 + file;
    } else {
        index = rank * 8 + file;
    }
    return table[index];
}

static int evaluate(const Position *pos) {
    int score = 0;
    int i;
    for (i = 0; i < 64; i++) {
        int piece = pos->board[i];
        int type;
        int value;
        if (piece == EMPTY) {
            continue;
        }
        type = piece_type(piece);
        value = piece_value[type] + square_table_value(type, i, piece_color(piece));
        if (piece > 0) {
            score += value;
        } else {
            score -= value;
        }
    }
    return pos->side == WHITE ? score : -score;
}

static int insufficient_material(const Position *pos) {
    int minors = 0;
    int i;
    for (i = 0; i < 64; i++) {
        int type = piece_type(pos->board[i]);
        if (type == PAWN || type == ROOK || type == QUEEN) {
            return 0;
        }
        if (type == KNIGHT || type == BISHOP) {
            minors++;
        }
    }
    return minors <= 1;
}

static int move_order_score(const Position *pos, int move) {
    int captured = pos->board[move_to(move)];
    int score = 0;
    if (move_flags(move) & FLAG_EN_PASSANT) {
        captured = -pos->side * PAWN;
    }
    if (captured != EMPTY) {
        score += 10 * piece_value[piece_type(captured)] -
                 piece_value[piece_type(pos->board[move_from(move)])] / 10;
    }
    if (move_promotion(move)) {
        score += piece_value[move_promotion(move)];
    }
    return score;
}

static void order_moves(const Position *pos, int *moves, int count) {
    int i;
    int j;
    for (i = 0; i < count; i++) {
        for (j = i + 1; j < count; j++) {
            if (move_order_score(pos, moves[j]) > move_order_score(pos, moves[i])) {
                int temp = moves[i];
                moves[i] = moves[j];
                moves[j] = temp;
            }
        }
    }
}

static int quiescence(Position *pos, int alpha, int beta, int ply) {
    int stand_pat = evaluate(pos);
    int moves[MAX_MOVES];
    int count;
    int i;
    search_nodes++;
    if (ply >= 32) {
        return stand_pat;
    }
    if (stand_pat >= beta) {
        return beta;
    }
    if (stand_pat > alpha) {
        alpha = stand_pat;
    }
    count = generate_legal_moves(pos, moves);
    if (count == 0) {
        if (in_check(pos, pos->side)) {
            return -MATE_SCORE + ply;
        }
        return 0;
    }
    order_moves(pos, moves, count);
    for (i = 0; i < count; i++) {
        int score;
        Position next;
        if (pos->board[move_to(moves[i])] == EMPTY &&
            !(move_flags(moves[i]) & FLAG_EN_PASSANT) &&
            !move_promotion(moves[i])) {
            continue;
        }
        next = *pos;
        apply_move(&next, moves[i]);
        score = -quiescence(&next, -beta, -alpha, ply + 1);
        if (score >= beta) {
            return beta;
        }
        if (score > alpha) {
            alpha = score;
        }
    }
    return alpha;
}

static int search(Position *pos, int depth, int alpha, int beta, int ply) {
    int moves[MAX_MOVES];
    int count;
    int i;
    search_nodes++;
    if (pos->halfmove >= 100 || insufficient_material(pos)) {
        return 0;
    }
    if (depth == 0) {
        return quiescence(pos, alpha, beta, ply);
    }
    count = generate_legal_moves(pos, moves);
    if (count == 0) {
        if (in_check(pos, pos->side)) {
            return -MATE_SCORE + ply;
        }
        return 0;
    }
    order_moves(pos, moves, count);
    for (i = 0; i < count; i++) {
        Position next = *pos;
        int score;
        apply_move(&next, moves[i]);
        score = -search(&next, depth - 1, -beta, -alpha, ply + 1);
        if (score >= beta) {
            return beta;
        }
        if (score > alpha) {
            alpha = score;
        }
    }
    return alpha;
}

static int find_best_move(Position *pos, int depth, int *best_score) {
    int moves[MAX_MOVES];
    int count = generate_legal_moves(pos, moves);
    int alpha = -INF_SCORE;
    int best_move = 0;
    int i;
    search_nodes = 0;
    if (count == 0) {
        *best_score = 0;
        return 0;
    }
    order_moves(pos, moves, count);
    best_move = moves[0];
    for (i = 0; i < count; i++) {
        Position next = *pos;
        int score;
        apply_move(&next, moves[i]);
        score = -search(&next, depth - 1, -INF_SCORE, -alpha, 1);
        if (score > alpha) {
            alpha = score;
            best_move = moves[i];
        }
    }
    *best_score = alpha;
    return best_move;
}

static void move_to_string(int move, char *text) {
    int from = move_from(move);
    int to = move_to(move);
    int promotion = move_promotion(move);
    text[0] = (char)('a' + file_of(from));
    text[1] = (char)('1' + rank_of(from));
    text[2] = (char)('a' + file_of(to));
    text[3] = (char)('1' + rank_of(to));
    if (promotion) {
        char letter = 'q';
        if (promotion == ROOK) {
            letter = 'r';
        } else if (promotion == BISHOP) {
            letter = 'b';
        } else if (promotion == KNIGHT) {
            letter = 'n';
        }
        text[4] = letter;
        text[5] = '\0';
    } else {
        text[4] = '\0';
    }
}

static int parse_fen(const char *fen, Position *pos) {
    int rank = 7;
    int file = 0;
    const char *p = fen;
    int i;
    for (i = 0; i < 64; i++) {
        pos->board[i] = EMPTY;
    }
    pos->side = WHITE;
    pos->castling = 0;
    pos->en_passant = -1;
    pos->halfmove = 0;
    pos->fullmove = 1;
    while (*p && *p != ' ') {
        char c = *p;
        if (c == '/') {
            rank--;
            file = 0;
            if (rank < 0) {
                return 0;
            }
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
            if (file > 8) {
                return 0;
            }
        } else {
            int type = 0;
            int color = isupper((unsigned char)c) ? WHITE : BLACK;
            char lower = (char)tolower((unsigned char)c);
            if (lower == 'p') {
                type = PAWN;
            } else if (lower == 'n') {
                type = KNIGHT;
            } else if (lower == 'b') {
                type = BISHOP;
            } else if (lower == 'r') {
                type = ROOK;
            } else if (lower == 'q') {
                type = QUEEN;
            } else if (lower == 'k') {
                type = KING;
            } else {
                return 0;
            }
            if (file > 7 || rank < 0) {
                return 0;
            }
            pos->board[make_square(file, rank)] = color * type;
            file++;
        }
        p++;
    }
    while (*p == ' ') {
        p++;
    }
    if (*p == 'b') {
        pos->side = BLACK;
        p++;
    } else if (*p == 'w') {
        pos->side = WHITE;
        p++;
    }
    while (*p == ' ') {
        p++;
    }
    while (*p && *p != ' ') {
        if (*p == 'K') {
            pos->castling |= CASTLE_WHITE_KING;
        } else if (*p == 'Q') {
            pos->castling |= CASTLE_WHITE_QUEEN;
        } else if (*p == 'k') {
            pos->castling |= CASTLE_BLACK_KING;
        } else if (*p == 'q') {
            pos->castling |= CASTLE_BLACK_QUEEN;
        }
        p++;
    }
    while (*p == ' ') {
        p++;
    }
    if (*p >= 'a' && *p <= 'h' && p[1] >= '1' && p[1] <= '8') {
        pos->en_passant = make_square(p[0] - 'a', p[1] - '1');
        p += 2;
    } else if (*p == '-') {
        p++;
    }
    while (*p == ' ') {
        p++;
    }
    if (*p) {
        pos->halfmove = atoi(p);
        while (*p && *p != ' ') {
            p++;
        }
        while (*p == ' ') {
            p++;
        }
        if (*p) {
            pos->fullmove = atoi(p);
        }
    }
    if (find_king(pos, WHITE) < 0 || find_king(pos, BLACK) < 0) {
        return 0;
    }
    return 1;
}

static char piece_letter(int piece) {
    static const char letters[7] = {'.', 'P', 'N', 'B', 'R', 'Q', 'K'};
    char letter = letters[piece_type(piece)];
    if (piece < 0) {
        letter = (char)tolower((unsigned char)letter);
    }
    return letter;
}

static int material_balance(const Position *pos) {
    int score = 0;
    int i;
    for (i = 0; i < 64; i++) {
        int piece = pos->board[i];
        if (piece != EMPTY && piece_type(piece) != KING) {
            score += piece > 0 ? piece_value[piece_type(piece)] : -piece_value[piece_type(piece)];
        }
    }
    return score;
}

static void print_captured(const Position *pos, int color) {
    static const int initial_count[7] = {0, 8, 2, 2, 2, 1, 1};
    int present[7] = {0, 0, 0, 0, 0, 0, 0};
    int type;
    int i;
    int printed = 0;
    for (i = 0; i < 64; i++) {
        if (piece_color(pos->board[i]) == -color) {
            present[piece_type(pos->board[i])]++;
        }
    }
    for (type = QUEEN; type >= PAWN; type--) {
        int missing = initial_count[type] - present[type];
        int j;
        for (j = 0; j < missing; j++) {
            printf("%c", piece_letter(-color * type));
            printed = 1;
        }
    }
    if (!printed) {
        printf("-");
    }
}

static void print_board(const Position *pos, int human_side) {
    int rank;
    int file;
    int balance = material_balance(pos);
    printf("\nCaptured by White: ");
    print_captured(pos, WHITE);
    printf("   Captured by Black: ");
    print_captured(pos, BLACK);
    printf("\nMaterial: ");
    if (balance > 0) {
        printf("White is up %.1f pawns\n", balance / 100.0);
    } else if (balance < 0) {
        printf("Black is up %.1f pawns\n", -balance / 100.0);
    } else {
        printf("equal\n");
    }
    if (human_side == WHITE) {
        printf("    a  b  c  d  e  f  g  h\n");
        for (rank = 7; rank >= 0; rank--) {
            printf(" %d ", rank + 1);
            for (file = 0; file < 8; file++) {
                printf(" %c ", piece_letter(pos->board[make_square(file, rank)]));
            }
            printf(" %d\n", rank + 1);
        }
        printf("    a  b  c  d  e  f  g  h\n");
    } else {
        printf("    h  g  f  e  d  c  b  a\n");
        for (rank = 0; rank < 8; rank++) {
            printf(" %d ", rank + 1);
            for (file = 7; file >= 0; file--) {
                printf(" %c ", piece_letter(pos->board[make_square(file, rank)]));
            }
            printf(" %d\n", rank + 1);
        }
        printf("    h  g  f  e  d  c  b  a\n");
    }
    printf("White pieces are uppercase, Black pieces are lowercase.\n");
}

static int read_line(char *buffer, int size) {
    size_t length;
    if (fgets(buffer, size, stdin) == NULL) {
        return 0;
    }
    length = strlen(buffer);
    while (length > 0 && (buffer[length - 1] == '\n' || buffer[length - 1] == '\r')) {
        buffer[length - 1] = '\0';
        length--;
    }
    return 1;
}

static void trim_and_lower(char *text) {
    int i;
    int start = 0;
    int end = (int)strlen(text);
    while (text[start] && isspace((unsigned char)text[start])) {
        start++;
    }
    while (end > start && isspace((unsigned char)text[end - 1])) {
        end--;
    }
    if (start > 0) {
        memmove(text, text + start, (size_t)(end - start));
    }
    text[end - start] = '\0';
    for (i = 0; text[i]; i++) {
        text[i] = (char)tolower((unsigned char)text[i]);
    }
}

static int parse_user_move(const Position *pos, const char *text, int *result) {
    int moves[MAX_MOVES];
    int count;
    int from;
    int to;
    int promotion = 0;
    int i;
    int fallback = -1;
    if (strlen(text) < 4 || strlen(text) > 5) {
        return 0;
    }
    if (text[0] < 'a' || text[0] > 'h' || text[1] < '1' || text[1] > '8' ||
        text[2] < 'a' || text[2] > 'h' || text[3] < '1' || text[3] > '8') {
        return 0;
    }
    if (strlen(text) == 5) {
        if (text[4] == 'q') {
            promotion = QUEEN;
        } else if (text[4] == 'r') {
            promotion = ROOK;
        } else if (text[4] == 'b') {
            promotion = BISHOP;
        } else if (text[4] == 'n') {
            promotion = KNIGHT;
        } else {
            return 0;
        }
    }
    from = make_square(text[0] - 'a', text[1] - '1');
    to = make_square(text[2] - 'a', text[3] - '1');
    count = generate_legal_moves(pos, moves);
    for (i = 0; i < count; i++) {
        if (move_from(moves[i]) == from && move_to(moves[i]) == to) {
            if (move_promotion(moves[i]) == promotion) {
                *result = moves[i];
                return 1;
            }
            if (promotion == 0 && move_promotion(moves[i]) == QUEEN) {
                fallback = moves[i];
            }
        }
    }
    if (fallback >= 0) {
        *result = fallback;
        return 1;
    }
    return 0;
}

static int game_result(const Position *pos, char *message, int size) {
    int moves[MAX_MOVES];
    int count = generate_legal_moves(pos, moves);
    if (count == 0) {
        if (in_check(pos, pos->side)) {
            snprintf(message, (size_t)size, "Checkmate. %s wins.",
                     pos->side == WHITE ? "Black" : "White");
        } else {
            snprintf(message, (size_t)size, "Stalemate. The game is a draw.");
        }
        return 1;
    }
    if (pos->halfmove >= 100) {
        snprintf(message, (size_t)size, "Draw by the fifty-move rule.");
        return 1;
    }
    if (insufficient_material(pos)) {
        snprintf(message, (size_t)size, "Draw by insufficient material.");
        return 1;
    }
    return 0;
}

static void print_legal_moves(const Position *pos) {
    int moves[MAX_MOVES];
    int count = generate_legal_moves(pos, moves);
    int i;
    printf("Legal moves (%d):", count);
    for (i = 0; i < count; i++) {
        char text[8];
        move_to_string(moves[i], text);
        printf(" %s", text);
    }
    printf("\n");
}

static void play_game(int human_side, int depth) {
    Position pos;
    Position history[MAX_HISTORY];
    char played[MAX_HISTORY][8];
    int history_count = 0;
    char line[128];
    char message[128];
    setup_start_position(&pos);
    printf("\nNew game. You play %s. Computer search depth is %d.\n",
           human_side == WHITE ? "White" : "Black", depth);
    printf("Enter moves like e2e4. Commands: moves, undo, resign, quit.\n");
    for (;;) {
        if (game_result(&pos, message, (int)sizeof(message))) {
            print_board(&pos, human_side);
            printf("%s\n", message);
            return;
        }
        print_board(&pos, human_side);
        if (in_check(&pos, pos.side)) {
            printf("%s is in check.\n", pos.side == WHITE ? "White" : "Black");
        }
        if (pos.side != human_side) {
            int score = 0;
            int move = find_best_move(&pos, depth, &score);
            char text[8];
            if (move == 0) {
                printf("Computer has no legal move.\n");
                return;
            }
            move_to_string(move, text);
            if (history_count < MAX_HISTORY) {
                history[history_count] = pos;
                strcpy(played[history_count], text);
                history_count++;
            }
            apply_move(&pos, move);
            printf("Computer plays %s (score %d centipawns, %lld positions searched).\n",
                   text, score, search_nodes);
            continue;
        }
        printf("Your move: ");
        fflush(stdout);
        if (!read_line(line, (int)sizeof(line))) {
            printf("\nInput closed. Game ended.\n");
            return;
        }
        trim_and_lower(line);
        if (line[0] == '\0') {
            printf("Please enter a move like e2e4, or type moves for the legal list.\n");
            continue;
        }
        if (strcmp(line, "quit") == 0) {
            printf("Game abandoned.\n");
            return;
        }
        if (strcmp(line, "resign") == 0) {
            printf("You resigned. Computer wins.\n");
            return;
        }
        if (strcmp(line, "moves") == 0) {
            print_legal_moves(&pos);
            continue;
        }
        if (strcmp(line, "undo") == 0) {
            if (history_count >= 2) {
                history_count -= 2;
                pos = history[history_count];
                printf("Took back the last two moves.\n");
            } else if (history_count == 1) {
                history_count = 0;
                pos = history[0];
                printf("Took back the last move.\n");
            } else {
                printf("Nothing to undo yet.\n");
            }
            continue;
        }
        {
            int move;
            if (!parse_user_move(&pos, line, &move)) {
                printf("Illegal or invalid move: %s. Type moves to see legal moves.\n", line);
                continue;
            }
            if (history_count < MAX_HISTORY) {
                history[history_count] = pos;
                move_to_string(move, played[history_count]);
                history_count++;
            }
            apply_move(&pos, move);
            printf("You played %s.\n", played[history_count - 1]);
        }
    }
}

static void print_how_to_play(void) {
    printf("\nHow to play\n");
    printf("You play against the computer. Enter moves in coordinate notation:\n");
    printf("the starting square followed by the target square, for example e2e4\n");
    printf("or g1f3. Castling is entered as the king move, for example e1g1.\n");
    printf("Pawn promotion defaults to a queen; add q, r, b, or n to choose,\n");
    printf("for example e7e8n promotes to a knight.\n");
    printf("During a game, type moves to list legal moves, undo to take back\n");
    printf("the last round, resign to resign, or quit to return to the menu.\n");
    printf("Difficulty is the minimax search depth, from 1 (easiest) to 4.\n");
    printf("The engine uses alpha-beta pruning, capture-first move ordering,\n");
    printf("quiescence search, and piece-square table evaluation.\n");
    printf("Full rules are implemented: castling, en passant, promotion,\n");
    printf("check, checkmate, stalemate, the fifty-move rule, and draws by\n");
    printf("insufficient material.\n");
}

static void run_perft_test(void) {
    Position pos;
    int depth;
    setup_start_position(&pos);
    printf("\nPerft test from the starting position\n");
    printf("Perft counts every legal move sequence to a fixed depth, so it\n");
    printf("proves the move generator handles all the rules correctly.\n");
    for (depth = 1; depth <= 3; depth++) {
        Position copy = pos;
        printf("perft(%d) = %lld\n", depth, perft(&copy, depth));
    }
    printf("Expected: perft(1) = 20, perft(2) = 400, perft(3) = 8902.\n");
}

static int join_fen_arguments(int argc, char **argv, int start, char *buffer, int size) {
    int i;
    buffer[0] = '\0';
    for (i = start; i < argc; i++) {
        if ((int)strlen(buffer) + (int)strlen(argv[i]) + 2 >= size) {
            return 0;
        }
        if (buffer[0] != '\0') {
            strcat(buffer, " ");
        }
        strcat(buffer, argv[i]);
    }
    return buffer[0] != '\0';
}

static int run_command_line_mode(int argc, char **argv) {
    Position pos;
    char fen[256];
    if (strcmp(argv[1], "perft") == 0) {
        int depth = argc > 2 ? atoi(argv[2]) : 3;
        if (depth < 0 || depth > 6) {
            printf("Depth must be between 0 and 6.\n");
            return 1;
        }
        if (argc > 3) {
            if (!join_fen_arguments(argc, argv, 3, fen, (int)sizeof(fen)) || !parse_fen(fen, &pos)) {
                printf("Invalid FEN position.\n");
                return 1;
            }
        } else {
            setup_start_position(&pos);
        }
        printf("perft(%d) = %lld\n", depth, perft(&pos, depth));
        return 0;
    }
    if (strcmp(argv[1], "legal") == 0) {
        int moves[MAX_MOVES];
        int count;
        int i;
        if (argc > 2) {
            if (!join_fen_arguments(argc, argv, 2, fen, (int)sizeof(fen)) || !parse_fen(fen, &pos)) {
                printf("Invalid FEN position.\n");
                return 1;
            }
        } else {
            setup_start_position(&pos);
        }
        count = generate_legal_moves(&pos, moves);
        printf("Legal moves: %d\n", count);
        for (i = 0; i < count; i++) {
            char text[8];
            move_to_string(moves[i], text);
            printf("%s\n", text);
        }
        return 0;
    }
    if (strcmp(argv[1], "bestmove") == 0) {
        int depth = argc > 2 ? atoi(argv[2]) : 3;
        int score = 0;
        int move;
        char text[8];
        char message[128];
        if (depth < 1 || depth > 6) {
            printf("Depth must be between 1 and 6.\n");
            return 1;
        }
        if (argc > 3) {
            if (!join_fen_arguments(argc, argv, 3, fen, (int)sizeof(fen)) || !parse_fen(fen, &pos)) {
                printf("Invalid FEN position.\n");
                return 1;
            }
        } else {
            setup_start_position(&pos);
        }
        if (game_result(&pos, message, (int)sizeof(message))) {
            printf("%s\n", message);
            return 0;
        }
        move = find_best_move(&pos, depth, &score);
        move_to_string(move, text);
        printf("Best move: %s (score %d centipawns, %lld positions searched)\n",
               text, score, search_nodes);
        return 0;
    }
    printf("Unknown mode: %s\n", argv[1]);
    printf("Modes: perft [depth] [FEN], legal [FEN], bestmove [depth] [FEN].\n");
    printf("Run without arguments for the interactive game.\n");
    return 1;
}

int main(int argc, char **argv) {
    int depth = 3;
    char line[128];
    if (argc > 1) {
        return run_command_line_mode(argc, argv);
    }
    printf("P9 Chess Engine with Minimax\n");
    for (;;) {
        int choice;
        char *end = NULL;
        printf("\nMenu\n");
        printf("1. Play as White\n");
        printf("2. Play as Black\n");
        printf("3. Set difficulty (search depth, currently %d)\n", depth);
        printf("4. How to play\n");
        printf("5. Run perft move-generation test\n");
        printf("6. Quit\n");
        printf("Enter your choice: ");
        fflush(stdout);
        if (!read_line(line, (int)sizeof(line))) {
            printf("\nInput closed. Goodbye.\n");
            return 0;
        }
        choice = (int)strtol(line, &end, 10);
        if (end == line) {
            printf("Invalid choice. Please enter a number from 1 to 6.\n");
            continue;
        }
        if (choice == 1) {
            play_game(WHITE, depth);
        } else if (choice == 2) {
            play_game(BLACK, depth);
        } else if (choice == 3) {
            int new_depth;
            printf("Enter search depth (1 easiest to 4 hardest): ");
            fflush(stdout);
            if (!read_line(line, (int)sizeof(line))) {
                printf("\nInput closed. Goodbye.\n");
                return 0;
            }
            new_depth = atoi(line);
            if (new_depth >= 1 && new_depth <= 4) {
                depth = new_depth;
                printf("Difficulty set to depth %d.\n", depth);
            } else {
                printf("Invalid depth. Keeping depth %d.\n", depth);
            }
        } else if (choice == 4) {
            print_how_to_play();
        } else if (choice == 5) {
            run_perft_test();
        } else if (choice == 6) {
            printf("Goodbye.\n");
            return 0;
        } else {
            printf("Invalid choice. Please enter a number from 1 to 6.\n");
        }
    }
}
