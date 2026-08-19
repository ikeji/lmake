/*
 * (lazy-make-configulation
 *   (task "default" ("generate")
 *     "./generate")
 *   (task "generate" ((this-file))
 *     (string-append "g++ -O3 -o " (this-target) " " (this-file)))
 *   (task "clean" ()
 *     "rm -f generate test_*")
 *   (define (test name)
 *     (task (string-append "test_" name) ((this-file))
 *       (string-append "g++ -g -D" name " -o " (this-target) " " (this-file))
 *       (string-append "./" (this-target)))))
 */

#include <algorithm>
#include <random>
#include <cassert>
#include <iostream>
#include <vector>
#include <functional>

const int BOARD_WIDTH = 3;
const int BOARD_HEIGHT = 3;
const int BOARD_SIZE = BOARD_WIDTH * BOARD_HEIGHT;

#define STRICT_FIND

using namespace std;
typedef uint8_t Piece;
typedef array<Piece, BOARD_SIZE> Board;
  
bool BREAK_FROM_GENERATE = true;
bool KEEP_FINDING = false;

int main() {

  auto d = [](Piece p, int digit) {
    //   0 1
    // 7     2
    // 6     3
    //   5 4
    return !!(p&(1<<digit));
  };

  assert(d(0,0) == false);
  assert(d(0,1) == false);
  assert(d(0,2) == false);
  assert(d(0,3) == false);
  assert(d(0,4) == false);
  assert(d(0,5) == false);
  assert(d(0,6) == false);
  assert(d(0,7) == false);

  auto dumpPiece = [&](Piece p) {
    auto dd = [&](int digit) {return d(p, digit)?1:0; };
    cout << "  "  << dd(0) << " " << dd(1) << endl;
    cout << dd(7) << "     "               << dd(2) << endl;
    cout << dd(6) << "     "               << dd(3) << endl;
    cout << "  "  << dd(5) << " " << dd(4) << endl;
    cout << endl;
  };

#ifdef TEST_DUMP_PIECE
  {
    // (lazy-make-configulation (test "TEST_DUMP_PIECE"))
    dumpPiece(0b00000001);
    dumpPiece(0b00000010);
    dumpPiece(0b00000100);
    dumpPiece(0b00001000);
    dumpPiece(0b00010000);
    dumpPiece(0b00100000);
    dumpPiece(0b01000000);
    dumpPiece(0b10000000);
    exit(0);
  }
#endif

  auto rotatePieceCCW = [](Piece p, int d) -> Piece {
    //   0 1
    // 7     2
    // 6     3
    //   5 4
    if (d == 0) return p;
    if (d == 1) return (p&0b11111100) >> 2 | (p&0b00000011) << 6;
    if (d == 2) return (p&0b11110000) >> 4 | (p&0b00001111) << 4;
    if (d == 3) return (p&0b11000000) >> 6 | (p&0b00111111) << 2;
    cout << "error" << endl;
    abort();
    return 0;
  };

  {
    assert(rotatePieceCCW(0b10000000, 0) == 0b10000000);
    assert(rotatePieceCCW(0b10000000, 1) == 0b00100000);
    assert(rotatePieceCCW(0b10000000, 2) == 0b00001000);
    assert(rotatePieceCCW(0b10000000, 3) == 0b00000010);
    assert(rotatePieceCCW(0b00000001, 0) == 0b00000001);
    assert(rotatePieceCCW(0b00000001, 1) == 0b01000000);
    assert(rotatePieceCCW(0b00000001, 2) == 0b00010000);
    assert(rotatePieceCCW(0b00000001, 3) == 0b00000100);
    assert(rotatePieceCCW(0b00000011, 0) == 0b00000011);
    assert(rotatePieceCCW(0b00000011, 1) == 0b11000000);
    assert(rotatePieceCCW(0b00000011, 2) == 0b00110000);
    assert(rotatePieceCCW(0b00000011, 3) == 0b00001100);
    assert(rotatePieceCCW(0b00000111, 0) == 0b00000111);
    assert(rotatePieceCCW(0b00000111, 1) == 0b11000001);
    assert(rotatePieceCCW(0b00000111, 2) == 0b01110000);
    assert(rotatePieceCCW(0b00000111, 3) == 0b00011100);

    auto r = rotatePieceCCW;
    Piece p = 0b10000000;
    p = r(p, 1);
    assert(p == 0b00100000);
    p = r(p, 1);
    assert(p == 0b00001000);
    p = r(p, 1);
    assert(p == 0b00000010);
    p = r(p, 1);
    assert(p == 0b10000000);
  }

  auto turn = [&](Piece p) -> Piece {
    //   0 1
    // 7     2
    // 6     3
    //   5 4
    //    ↓
    //   1 0
    // 2     7
    // 3     6
    //   4 5
    auto t = [&] (int f, int t) {
      if (d(p, f)) {
        return 1 << t;
      } else {
        return 0;
      }
    };
    return t(0, 1) | t(1, 0) | t(2, 7) | t(3, 6) | t(4, 5) | t(5, 4) | t(6, 3) | t(7, 2);
  };

#ifdef TEST_TURN
  {
    // (lazy-make-configulation (test "TEST_TURN"))
    assert(turn(0) == 0);
    assert(turn(1<<0) == 1<<1);
    assert(turn(1<<1) == 1<<0);
    assert(turn(1<<2) == 1<<7);
    assert(turn(1<<3) == 1<<6);
    assert(turn(1<<4) == 1<<5);
    assert(turn(1<<5) == 1<<4);
    assert(turn(1<<6) == 1<<3);
    assert(turn(1<<7) == 1<<2);
    assert(turn(255) == 255);
    assert(turn(0x1e) == 0xe1);
    assert(turn(0x78) == 0x78);
    exit(0);
  }
#endif

  cout << "Generate pieces" << endl;
  vector<Piece> pieces;
  for (int i = 0; i < 256; i++) {
    bool exists = false;
    for (int j=0;j<pieces.size();j++) {
      auto piece = pieces.at(j);
      if (piece == i ||
          rotatePieceCCW(piece, 1) == i ||
          rotatePieceCCW(piece, 2) == i ||
          rotatePieceCCW(piece, 3) == i) {
        exists = true;
        break;
      }
      auto turni = turn(i);
      if (piece == turni ||
          rotatePieceCCW(piece, 1) == turni ||
          rotatePieceCCW(piece, 2) == turni ||
          rotatePieceCCW(piece, 3) == turni) {
        exists = true;
        break;
      }
    }
    if (!exists) pieces.push_back(i);
  }

  cout << "Generated " << pieces.size() << " pieces" << endl;
#ifdef TEST_PIECES
  {
    // (lazy-make-configulation (test "TEST_PIECES"))
    for (int i=0;i<pieces.size();i++) {
      cout << (int)pieces.at(i) << endl;
      dumpPiece(pieces.at(i));
    }
    exit(0);
  }
#endif

#if not defined(SIMPLE_GENERATE)
  random_device seed_gen;
  mt19937 engine(seed_gen());
  shuffle(pieces.begin(), pieces.end(), engine);
#endif

#ifdef TEST_SHUFFLED_PIECES
  {
    // (lazy-make-configulation (test "TEST_SHUFFLED_PIECES"))
    for (int i=0;i<pieces.size();i++) {
      dumpPiece(pieces.at(i));
    }
    exit(0);
  }
#endif

  auto canPut = [&](Board b, Piece p, int pos) {
    //   0 1
    // 7     2
    // 6     3
    //   5 4
    if (pos >= 3) {
      Piece bp = b[pos-3];
      if (d(bp, 5) == d(p, 0) || d(bp, 4) == d(p, 1)) return false;
    }
    if (pos%3 > 0) {
      Piece bp = b[pos-1];
      if (d(bp, 2) == d(p, 7) || d(bp, 3) == d(p, 6)) return false;
    }
    return true;
  };
  
  auto dumpBoard = [&](const Board& b) {
    for (int r =0;r<BOARD_HEIGHT;r++) {
      int c;
      auto dd = [&](int digit) {return d(b[r*3+c], digit)?1:0; };
      for (c=0;c<BOARD_WIDTH;c++) {
        cout << "  " << dd(0) << " " << dd(1) << "  ";
      }
      cout << endl;
      for (c=0;c<BOARD_WIDTH;c++) {
        cout << "" << dd(7) << "     " << dd(2) << "";
      }
      cout << endl;
      for (c=0;c<BOARD_WIDTH;c++) {
        cout << "" << dd(6) << "     " << dd(3) << "";
      }
      cout << endl;
      for (c=0;c<BOARD_WIDTH;c++) {
        cout << "  " << dd(5) << " " << dd(4) << "  ";
      }
      cout << endl;
    }
  };

  auto dumpBoardJson = [&](const Board& b) {
    cout << "/*" << endl;
    dumpBoard(b);
    cout << "*/" << endl;
    cout << "var ptn = [";
    for (int i=0;i<BOARD_SIZE;i++) {
      cout << (int)b[i] << ",";
    }
    cout << "];" << endl;
  };

  function<bool(const vector<Piece>&, bool*, Board&,int,function<bool(const Board&)>)> generateImpl =
    [&canPut, &generateImpl, &rotatePieceCCW, &turn](
        const vector<Piece>& pieces, bool used[], Board& b, int pos, function<bool(const Board&)> callback) -> bool {
    if (pos == BOARD_SIZE) {
      //cout << "found" << endl;
      return callback(b);
    }
    for (int j=0;j<pieces.size();j++) {
      if (used[j]) continue;
      Piece p = pieces[j];
      used[j] = true;
      auto& r = rotatePieceCCW;
      Piece t = turn(p);
      Piece candidates[] = {
        p, r(p, 1), r(p, 2), r(p, 3),
        t, r(t, 1), r(t, 2), r(t, 3),
      };
      for (int i=0;i<8;i++) {
        bool f = false;
        for (int k=0;k<i;k++) {
          if (candidates[i] == candidates[k]) {
            f=true;
            break;
          }
        }
        if (f) continue;
        if (canPut(b, candidates[i], pos)) {
          b[pos] = candidates[i];
          if (generateImpl(pieces, used, b, pos+1, callback)) {
            return BREAK_FROM_GENERATE;
          }
        }
      }
      used[j] = false;
    }
    return KEEP_FINDING;
  };
#ifdef SIMPLE_GENERATE
  {
    // (lazy-make-configulation (test "SIMPLE_GENERATE"))
    Board b;
    bool used[pieces.size()];
    for (int i=0;i<pieces.size();i++) {
      used[i]=false;
    }
    int count = 0;
    generateImpl(pieces, used, b, 0, [&](const Board& b){
        dumpBoard(b);
        count++;
        cout << count << endl << endl;
        return false;
    });
    exit(0);
  }
#endif

  auto isExactSameBoard = [&](const Board& a, const Board& b) {
    for (int i=0;i<BOARD_SIZE;i++) {
      if (a[i] != b[i]) return false;
    }
    return true;
  };

  auto rotateBoardCCW = [&](Board out, const Board& in) {
    // 1 2 3
    // 4 5 6
    // 7 8 9
    // ↓
    // 3 6 9
    // 2 5 8
    // 1 4 7
    for (int i=0;i<BOARD_SIZE;i++) {
      out[i] = rotatePieceCCW(in[i%3*BOARD_WIDTH+2-(i/3)], 1);
    }
  };

#ifdef TEST_ROTATE_BOARD
  {
    // (lazy-make-configulation (test "TEST_ROTATE_BOARD"))
    Board test = {1<<2,2<<2,3<<2,4<<2,5<<2,6<<2,7<<2,8<<2,9<<2};
    Board testOutput;
    rotateBoardCCW(testOutput, test);
    dumpBoard(testOutput);
    assert(testOutput[0] == 3);
    assert(testOutput[1] == 6);
    assert(testOutput[2] == 9);
    assert(testOutput[3] == 2);
    assert(testOutput[4] == 5);
    assert(testOutput[5] == 8);
    assert(testOutput[6] == 1);
    assert(testOutput[7] == 4);
    assert(testOutput[8] == 7);
    exit(0);
  }
#endif

  auto turnBoard = [&](Board out, const Board& in) {
    for (int i=0;i<BOARD_SIZE;i++) {
      out[i] = turn(in[2-i%3+(i/3)*BOARD_WIDTH]);
    }
  };

#ifdef TEST_TURN_BOARD
  {
    // (lazy-make-configulation (test "TEST_TURN_BOARD"))
    Board test = {0, 1<<0, 1<<1,1<<2,1<<3,1<<4,1<<5,1<<6,1<<7};
    Board testOutput;
    turnBoard(testOutput, test);
    dumpBoard(test);
    cout << endl;
    dumpBoard(testOutput);
    assert(testOutput[0] == 1<<0);
    assert(testOutput[1] == 1<<1);
    assert(testOutput[2] == 0);
    assert(testOutput[3] == 1<<5);
    assert(testOutput[4] == 1<<6);
    assert(testOutput[5] == 1<<7);
    assert(testOutput[6] == 1<<2);
    assert(testOutput[7] == 1<<3);
    assert(testOutput[8] == 1<<4);
    exit(0);
  }
#endif

  auto isSameBoard = [
      &isExactSameBoard, &rotateBoardCCW, &turnBoard](const Board& a, const Board& b) {
    if (isExactSameBoard(a, b)) return true;
    Board a90;
    rotateBoardCCW(a90, a);
    if (isExactSameBoard(a90, b)) return true;
    Board a180;
    rotateBoardCCW(a180, a90);
    if (isExactSameBoard(a180, b)) return true;
    Board a270;
    rotateBoardCCW(a270, a180);
    if (isExactSameBoard(a270, b)) return true;
    Board at;
    turnBoard(at, a);
    if (isExactSameBoard(at, b)) return true;
    Board at90;
    rotateBoardCCW(at90, at);
    if (isExactSameBoard(at90, b)) return true;
    Board at180;
    rotateBoardCCW(at180, at90);
    if (isExactSameBoard(at180, b)) return true;
    Board at270;
    rotateBoardCCW(at270, at180);
    if (isExactSameBoard(at270, b)) return true;
    return false;
  };

#ifdef TEST_IS_SAME_BOARD
  {
    // (lazy-make-configulation (test "TEST_IS_SAME_BOARD"))
    Board b = {103,67,195,2,211,227,63,9,170,};
    Board b2 = {103,67,195,2,211,227,207,9,170,};
    assert(isSameBoard(b, b2) == false);
    exit(0);
  }
#endif

  int checkCount = 0;
  int foundCount = 0;
  auto validate = [
      &foundCount, &checkCount, &generateImpl, &isSameBoard, &dumpBoardJson](
          const Board& b) {
    checkCount++;
    if (checkCount%10000000 == 1) cout << "." << flush;
    vector<Piece> usedPieces;
    for(int i=0;i<BOARD_SIZE;i++) {
      usedPieces.push_back(b[i]);
    }
    Board newboard;
    bool newUsed[usedPieces.size()];
    for (int i=0;i<usedPieces.size();i++) {
      newUsed[i] = false;
    }
#ifdef STRICT_FIND
    bool foundDifferentAsnwer = false;
#else
    vector<Board> answers;
    answers.push_back(b);
#endif
    generateImpl(usedPieces, newUsed, newboard, 0, [&](const Board& newboard) {
#ifdef STRICT_FIND
        if(!isSameBoard(b, newboard)) {
          foundDifferentAsnwer = true;
          return BREAK_FROM_GENERATE;
        }
#else
        for (int i=0;i<answers.size();i++) {
          if (!isSameBoard(newboard, answers[i])) {
            answers.push_back(newboard);
            if (answers.size() > 10) {
              return BREAK_FROM_GENERATE;
            }
          }
        }
#endif
        return KEEP_FINDING;
    });
#ifdef STRICT_FIND
    if (!foundDifferentAsnwer) {
#else
    if (answers.size() <= 10) {
#endif
      foundCount++;
      cout << "unique: " << foundCount << "/" << checkCount << endl;
      dumpBoardJson(b);
    }
    return KEEP_FINDING;
  };
#ifdef TEST_VALIDATE
  {
    // (lazy-make-configulation (test "TEST_VALIDATE"))
    Board b = {103,67,195,2,211,227,63,9,170,};
    assert(validate(b) == false);
    Board b2 = {7,94,1,47,5,87,30,63,25,};
    assert(validate(b2) == false);
    exit(0);
  }
#endif

  auto generate = [&generateImpl](const vector<Piece>& pieces, function<bool(const Board& b)> callback) {
    Board b;
    bool used[pieces.size()];
    for (int i=0;i<pieces.size();i++) {
      used[i]=false;
    }
    generateImpl(pieces, used, b, 0, callback);
  };

#ifdef GENERATE_ONE
  {
    generate(pieces, validate);
    exit(0);
  }
#endif

  if (0){
    int tries = 0;
    for(;;) {
      int shuffleCount = 0;
      generate(pieces, [&shuffleCount, &validate](const Board& b) {
          shuffleCount++;
          if (shuffleCount>100000) return BREAK_FROM_GENERATE;
          return validate(b);
      });
      if(foundCount > 0) break;
      shuffle(pieces.begin(), pieces.end(), engine);
      //cout << "shuffle" << endl;
    }
  }
}

