#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#undef SIZE
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include <complex>

#include <visa.h>
#include "sub_visa.h"
#include "Gui.h"
#include "Butterworth.h"

#include "Commands.h"
#define FILENAME_RAW "01_raw.csv"
#define FILENAME_FFT "02_fft.csv"
#define FILENAME_LPF "03_lpf.csv"
#define FILENAME_BODE_GAIN "04_bode_gain.csv"
#define FILENAME_BODE_PHASE "05_bode_phase.csv"

#define PI acos(-1)
#define SIZE 32768
#define DT (0.1/SIZE)

#define N_TH 3
#define N_FREQS 17
#define FREQS 10,20,50,100,200,500,1e3,2e3,5e3,10e3,20e3,50e3,60e3,70e3,80e3,90e3,100e3

// ImGuiのWindowの関数
void ShowWindow1(const char title[]);

int main() {
    // GUI初期化
    Gui::Initialize(
        "ImPlot sample",
        0, 30, 1100, 780
    );
    if (Gui::GetWindow() == nullptr) {
        std::cerr << "[Error] Failed to initialize GUI\n";
        return -1;
    }

    // メインループ
    while (!glfwWindowShouldClose(Gui::GetWindow())) {
        // フレーム開始
        Gui::BeginFrame();

        // ウィンドウ描画
        /*** 描画したいImGuiのWindowをここに記述する ***/
        ShowWindow1("Generate waveform");

        // フレーム描画・スワップ
        Gui::EndFrame();
    }
    // GUI終了処理
    Gui::Shutdown();
    return 0;
}

// ウィンドウの定義
void ShowWindow1(const char title[]) {
    static std::string text = "";
    static double frequency = 100e3;
    static double amplitude = 1.0;
    static double phase_deg = 0.0;
    static double noize = 0.0; // 追加
    static int func = 0;
    // ウィンドウ開始
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(660 * Gui::monitorScale, 240 * Gui::monitorScale), ImGuiCond_FirstUseEver);
    ImGui::Begin(title);
    /*** 描画したいImGuiのWidgetやImPlotのPlotをここに記述する ***/
    ImGui::InputDouble("Frequency (Hz)", &frequency, 100.0, 1000.0, "%.1f");
    ImGui::InputDouble("Amplitude (V)", &amplitude, 0.1, 1.0, "%.2f");
    ImGui::InputDouble("Phase (Deg.)", &phase_deg, 0.1, 1.0, "%.2f");
    ImGui::InputDouble("Noize (V)", &noize, 0.1, 1.0, "%.2f"); // 追加
    if (ImGui::Button("Save")) {
        // ボタンが押されたらここが実行される
        // 波形データ生成
        double times[SIZE] = { 0 }, waveform[SIZE] = { 0 };
        /*** 適切なコードを入力 ***************************************/
        


        /*** ここまで *************************************************/
    }
    ImGui::SameLine();
    ImGui::Text(text.c_str());
    // ウィンドウ終了
    ImGui::End();
}
