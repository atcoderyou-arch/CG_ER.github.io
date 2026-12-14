/*
261208
単体テスト

GameStateのメソッドを中心に単体テスト
他は、結合や総合テストで確認する(JavaScriptのテストコードで結合確認。通しで総合テスト)
（g++はパスがとおっていないため）
（-Wall と -Wextraは、警告を有効にするため）

clang++ -std=c++17 -Wall -Wextra test_gamestate.cpp -o test_gamestate
./test_gamestate


*/

#include <cassert>
#include <iostream>
#include <vector>
#include <string>

// Algorithm.cpp の main() と衝突しないよう
#define main algorithm_original_main
#include "Algorithm.cpp"
#undef main


namespace{
    GameSetup makeSetup(int mode, bool p1Cpu = false, int p1Str = -1,
    bool p2Cpu = true,int p2Str = CPU_WEAK) {
        GameSetup setup{};
        setup.boardSize = BOARD_SIZE;
        setup.game_mode = mode;
        setup.player1_isCPU = p1Cpu;
        setup.player1_CPUstrength = p1Str;
        setup.player2_isCPU = p2Cpu;
        setup.player2_CPUstrength = p2Str;
        return setup;
    }



// 1. 初期化・モード判定・プレイヤー情報取得のテスト
void testInitAndPlayerGetters() {
    GameState state;
    // 人間(先手) vs CPU弱(後手), 通常モード
    assert(state.init(makeSetup(NORMAL_MODE, false, -1, true, CPU_WEAK)) == 0);
    state.resetBoard();

    assert(state.getGameMode() == NORMAL_MODE);
    assert(state.isNormalMode());
    assert(!state.isDeleteMode());

    assert(state.isFirstPlayerTurn());
    assert(state.isPlayerTurn());
    assert(!state.isCurrentPlayerCPU());
    assert(state.getCurrentPlayerName() == "あなた");
    assert(state.getPlayerName(0) == "あなた");
    assert(state.getPlayerName(1) == "コンピュータ");

    // 1手進めると後手(CPU)番になる
    state.advance(0);
    assert(!state.isFirstPlayerTurn());
    assert(!state.isPlayerTurn());
    assert(state.isCurrentPlayerCPU());
    assert(state.getCurrentPlayerName() == "コンピュータ");
    assert(state.getCPULevel() == CPU_WEAK);


    // 消去モード・CPU強(先手) vs 人間(後手)
    assert(state.init(makeSetup(DELETE_MODE, true, CPU_STRONG, false, -1)) == 0);
    state.resetBoard();
    assert(state.getGameMode() == DELETE_MODE);
    assert(!state.isNormalMode());
    assert(state.isDeleteMode());
    assert(state.getCPULevel() == CPU_STRONG);
    assert(state.getPlayerName(0) == "コンピュータ");
    assert(state.getPlayerName(1) == "あなた");
}

// 2. 合法手・盤面更新・駒取得のテスト
void testBoardActionsAndPieces() {
    GameState state;
    state.init(makeSetup(NORMAL_MODE));
    state.resetBoard();
    // 初期状態では全てのマスが空であることを確認
    assert(state.legalActions().size() == 9);
    //異常値を弾くかのチェック
    assert(!state.isValidAction(-1));
    assert(!state.isValidAction(9));   

    for (int i = 0; i < 9; ++i){
        //合法手の確認
        assert(state.isValidAction(i));
        //oxの駒が置かれていないことを確認
        assert(!state.isPutOX(i));
    }

    // 先手(x)が 4 に置く -> 盤面 swap 後は後手(o)番
    state.advance(4);
    assert(state.isPutOX(4));
    assert(!state.isValidAction(4)); // すでに置かれている
    assert(state.legalActions().size() == 8); // 1 手減る
    assert(state.getPutOX(4) == "x");

    // 後手(o)が 0 に置く -> 盤面 swap 後は先手(x)番
    state.advance(0);
    assert(state.isPutOX(0));
    assert(!state.isValidAction(0)); // すでに置かれている
    assert(state.legalActions().size() == 7); // 1 手減る
    assert(state.getPutOX(0) == "o");

}


//ここから単体テスト作成再開する

// 3. 勝敗判定（横・縦・斜め・9手目勝利・引き分け）のテスト
void testWinAndDrawJudgement() {
    // 横一列勝利（P1: 0,1,2）
    {
        GameState s;
        s.init(makeSetup(NORMAL_MODE));
        s.resetBoard();
        for (int m : {0, 3, 1, 4, 2}) s.advance(m); // P1:0,1,2 P2:3,4
        assert(s.isLose());
        assert(s.isDone());
        assert(!s.isDraw());
        assert(s.isPlayer1Win());
        assert(s.getWinnerName() == "あなた");
    }

    // 縦一列勝利（P2: 1,4,7）
    {
        GameState s;
        s.init(makeSetup(NORMAL_MODE));
        s.resetBoard();
        for (int m : {0, 1, 2, 4, 3, 7}) s.advance(m); // P1:0,2,3 P2:1,4,7
        assert(s.isLose());
        assert(s.isDone());
        assert(!s.isDraw());
        assert(!s.isPlayer1Win());
        assert(s.getWinnerName() == "コンピュータ");
    }

    //斜め勝利（P1: 0,4,8）
    {
        GameState s;
        s.init(makeSetup(NORMAL_MODE));
        s.resetBoard();
        for (int m : {0, 1,4,2,8}) s.advance(m); // P1:0,4,8 P2:1,2
        assert(s.isLose());
        assert(s.isDone());
        assert(s.isPlayer1Win());
    }

    // 9手目ちょうどで3目揃った場合（引き分けにならず勝ちになること）
    {
        GameState s;
        s.init(makeSetup(NORMAL_MODE));
        s.resetBoard();
        // P1: 0, 2, 3, 7, 6 (左列 0-3-6 完成) / P2: 1, 4, 5, 8
        for (int m : {0, 1, 2, 4, 3, 5, 7, 8, 6}) s.advance(m);
        assert(s.isLose());
        assert(s.isDone());
        assert(!s.isDraw());
        assert(s.isPlayer1Win());
    }

    //引き分け
    {
        GameState s;
        s.init(makeSetup(NORMAL_MODE));
        s.resetBoard();
        // P1: 0, 2, 3, 7, 5 / P2: 1, 4, 6, 8
        for (int m : {0, 1, 2, 4, 3, 5, 7, 6, 8}) s.advance(m);
        assert(!s.isLose());
        assert(s.isDone());
        assert(s.isDraw());
    }

}


// 4. 消去モード（DELETE_MODE）のキュー・削除・次消去マスのテスト
void testDeleteModeMethods() {
    GameState s;
    s.init(makeSetup(DELETE_MODE));
    s.resetBoard();

    assert(s.getQueSize() == 0);
    assert(!s.isPutOnSixOX());
    assert(!s.isNextDeleteCell(0));
    assert(!s.isNextNextDeleteCell(0));

    // 1〜5手目までは6個未満
    const int firstFive[] = {0,1,2,3,4};
    for (int i = 0; i < 5; i++){
        s.advance(firstFive[i]);
        s.deleteCell();
        assert(s.getQueSize() == i + 1);
        assert(!s.isPutOnSixOX());
    }

    // 6手目でキューが6個になる
    s.advance(5);
    s.deleteCell();
    assert(s.getQueSize() == 6);
    assert(s.isPutOnSixOX());
    assert(s.getNextDelMyPos() == 0);
    assert(s.getNextDelEnemyPos() == 1);
    assert(s.isNextDeleteCell(0));
    assert(!s.isNextDeleteCell(1));
    assert(s.isNextNextDeleteCell(1));

    // 7手目（index=6）を打って deleteCell() すると最古の 0 が盤面から消えて再び置けるようになる
    s.advance(6);
    assert(s.getQueSize() == 7);
    s.deleteCell();
    assert(s.getQueSize() == 6);
    assert(!s.isPutOX(0)); // 0 が消えていることを確認
    assert(s.isValidAction(0)); // 0 が置けるようになっていることを確認
    assert(s.getNextDelMyPos() == 1);
    assert(s.getNextDelEnemyPos() == 2);

    // リセットでキューと盤面がクリアされる
    s.resetBoard();
    assert(s.getQueSize() == 0);
    assert(!s.isPutOnSixOX());
    assert(s.legalActions().size() == 9);

}

// 5. getScore() のテスト
void testScore() {
    // 負け状態なら getScore() は -1
    {
        GameState s;
        s.init(makeSetup(NORMAL_MODE));
        s.resetBoard();
        for (int m : {0, 3, 1, 4, 2}) s.advance(m); // P1:0,1,2 P2:3,4
        assert(s.getScore() == -1);
    }

    //引き分け状態なら getScore() は 0
    {
        GameState s;
        s.init(makeSetup(NORMAL_MODE));
        s.resetBoard();
        for (int m : {0, 1, 2, 4, 3, 5, 7, 6, 8}) s.advance(m); // 引き分け
        assert(s.getScore() == 0);
    }


}

//6. evaluate() のテスト TODO: 実装がまだ不十分なので、テストは後回し
void testEvaluate() {
    
}


} //namesapce


int main(){
    testInitAndPlayerGetters();
    testBoardActionsAndPieces();
    testWinAndDrawJudgement();
    testDeleteModeMethods();
    testScore();
    testEvaluate(); //TODO

    std::cout << "All GameState unit tests passed!" << std::endl;
    return 0;
}


