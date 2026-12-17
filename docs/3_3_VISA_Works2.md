# 計測器（ファンクションジェネレータやオシロスコープなど）への設定の書き込み、及び読み込み

## 課題1
ファンクションジェネレータ及びオシロスコープの操作パネルをPCの画面上に再現する。

![Work2](./images/visa_03_01.png)

1. ImGuiのウィジェットを使って操作パネルを再現する。
1. 計測器のマニュアルから該当するコマンドを探す。
   * 横河計測DL2022 [マニュアル](https://cdn.tmi.yokogawa.com/IM710105-17.jp.pdf)
   * NF回路設計ブロックWF1973 [マニュアル](https://www.nfcorp.co.jp/files/WF1973_74_InstructionManual_ExternalControl_Jp.pdf)
1. main関数の最初と最後にVISAのリソースマネージャーの初期化と終了処理を追加する。

	```cpp
	int main() {
		ViSession defaultRM, awg, scope;
		viOpenDefaultRM(&defaultRM);
		viOpen(defaultRM, "USB0::ここにはNI MAXで調べたVISAアドレスを入力する::INSTR", VI_NULL, VI_NULL, &awg);
		viOpen(defaultRM, "USB0::ここにはNI MAXで調べたVISAアドレスを入力する::INSTR", VI_NULL, VI_NULL, &scope);
	
		/* 途中省略 */
	
		viClose(scope);
		viClose(awg);
		viClose(defaultRM);
	}
	```

1. ImGuiのウィジェットにコマンドを割り当てる。

	```cpp
	void ShowWindow4(const ViSession awg) {
	    // ウィンドウ開始
	    ImGui::SetNextWindowSize(ImVec2(500 * Gui::monitorScale, 450 * Gui::monitorScale), ImGuiCond_FirstUseEver);
	    ImGui::Begin("AWG");
	    /*** 描画したいImGuiのWidgetやImPlotのPlotをここに記述する ***/
	    static float freq = 1000, ampl = 1;
	    ImGui::InputFloat("Freq.", &freq, 1, 1);
	    ImGui::InputFloat("Ampl.", &ampl, 1, 1);
	    if(ImGui::Button("Set")){
	        /*** 48ページ, 「2.3.20 周波数 設定/問合せ」参照 ***/
	        /*** https://www.nfcorp.co.jp/files/WF1973_74_InstructionManual_ExternalControl_Jp.pdf ***/
	        char ret[256];
	        viPrintf(awg, ":SOURce1:FREQuency %e\n", freq);
	        viQueryf(awg, ":SOURce1:FREQuency?\n", "%255t", ret);
	        freq = atof(ret);
	        /*** 50ページ, 「2.3.23 振幅 設定/問合せ」参照 ***/
	        viPrintf(awg, "XXXXXXXXXXXXXXX %e\n", ampl);
	        viQueryf(awg, "XXXXXXXXXXXXXXX?\n", "%255t", ret);
	        ampl = atof(ret);
	    }
	    ImGui::SameLine();
	    if (ImGui::Button("Out")) {
	        static bool state = false;
	        if (state) {
	            /*** 42ページ参照 ***/
	            viPrintf(awg, "XXXXXXXXXXXXXXX OFF\n");
	        }
	        else {
	            /*** 42ページ参照 ***/
	            viPrintf(awg, "XXXXXXXXXXXXXXX ON\n");
	        }
	        state = !state;
	    }
	    ImGui::Text("%f Hz, %f V", freq, ampl);
	    // ウィンドウ終了
	    ImGui::End();
	}
	
	void ShowWindow5(const ViSession scope) {
	    // ウィンドウ開始
	    ImGui::SetNextWindowSize(ImVec2(500 * Gui::monitorScale, 450 * Gui::monitorScale), ImGuiCond_FirstUseEver);
	    ImGui::Begin("Scope");
	    /*** 描画したいImGuiのWidgetやImPlotのPlotをここに記述する ***/
	    static double tdiv = 1e-3, vdiv1 = 0.1, vdiv2=0.1;
	    ImGui::InputDouble("Time/Div", &tdiv, 1, 1);
	    ImGui::InputDouble("Ch1 Volts/Div", &vdiv1, 1, 1);
	    ImGui::InputDouble("Ch2 Volts/Div", &vdiv2, 1, 1);
	    if (ImGui::Button("Set")) {
	        /*** 5-238, 5-79ページ参照 ***/
	        /*** https://cdn.tmi.yokogawa.com/IM710105-17.jp.pdf ***/
 			/*** 1,2,5以外の係数は基本的には送らない ***/
	        viPrintf(scope, "XXXXXXXXXXXXXXX %1.0e\n", tdiv);
	        viPrintf(scope, "XXXXXXXXXXXXXXX %1.0e\n", vdiv1);
	        viPrintf(scope, "XXXXXXXXXXXXXXX %1.0e\n", vdiv2);
	    }
	    if (ImGui::Button("Auto")) {
	        /*** 5-75ページ参照 ***/
	        viPrintf(scope, "XXXXXXXXXXXXXXX\n");
	    }
	    ImGui::SameLine();
	    if (ImGui::Button("Run/Stop")) {
	        static bool state = true;
	        if (state) {
	            /*** 5-234ページ参照 ***/
	            viPrintf(scope, "XXXXXXXXXXXXXXX\n");
	        }
	        else {
	            /*** 5-232ページ参照 ***/
	            viPrintf(scope,"XXXXXXXXXXXXXXX\n");
	        }
			state = !state;
	    }
	    ImGui::SameLine();
	    static std::vector<double> times, voltages[2];
	    if (ImGui::Button("Capture")) {
	        /*** ここから *************************************************/
	        // 現在の状態(RunまたはStop)を調べます
	        char ret[256];
	        viQueryf(scope, ":STATus:CONDition?\n", "%255t", &ret);
	        int isState = std::atoi(ret);
 	        // 波形を取得しますた
	        getWaveform(scope, 1, times, voltages[0]);
	        getWaveform(scope, 2, times, voltages[1]);
 	        // 波形疎保存します
	        FILE* fp;
 	        fp = fopen(FILENAME_RAW, "w");
	        if (fp != nullptr) {
 				fprintf(fp, "t (s), v (V)\n");
				for (int i = 0; i < times.size(); i++) {
					fprintf(fp, "%e, %e, %e\n", times[i], voltages[0], voltages[1]);
				}
				fclose(fp);
			}
 			else {
				printf("File open error.\n");
 			}
	        // 状態を元に戻します
	        if (isState == 1) {
		        viPrintf(scope, "STARt\n");
	        }
	        /*** ここまで *************************************************/
	    }
	    ImPlot::SetNextAxesToFit();
	    if (ImPlot::BeginPlot("Waveform", ImVec2(-1, -1))) {
	        ImPlot::SetupAxis(ImAxis_X1, "Time (s)");
	        ImPlot::SetupAxis(ImAxis_Y1, "Volts (V)");
	        ImPlot::PlotLine("Ch1", times.data(), voltages[0].data(), times.size());
	        ImPlot::PlotLine("Ch2", times.data(), voltages[1].data(), times.size());
	        ImPlot::EndPlot();
	    }
	    // ウィンドウ終了
	    ImGui::End();
	}

	 void getWaveform(const ViSession scope, const int ch, std::vector<double>& times, std::vector<double>& voltage) {
	    char ret[256];
	    // Scopeのバッファをクリアします
	    viClear(scope);
	    while (1) {
	        viQueryf(scope, ":STATus:ERRor?\n", "%255t", ret);
	        printf("Error Queue: %s\n", ret);
	        if (ret[0] == '0') break; // "0,\"No error\"" になったら終了
	    }
	    // 波形の長さを調べます
	    int length = 0;
	    length = 0;
	    viQueryf(scope, ":ACQuire:RLENgth?\n", "%s %d", ret, &length);
	    printf(":ACQuire:RLENgth %d\n", length);
	    voltage.resize(length);
	    times.resize(length);
	
	    // サンプリングレートを取得します
	    double sampleRate = 0;
	    viQueryf(scope, ":WAVeform:SRATe?\n", "%s %lf", ret, &sampleRate);
	    printf(":WAVeform:SRATe %f\n", sampleRate);
	    // トリガー位置を取得します
	    int trig_pos = 0;
	    viQueryf(scope, ":WAVeform:TRIGger?\n", "%s %d", ret, &trig_pos);
	    printf(":WAVeform:TRIGger %d", trig_pos);
	    for (int i = 0; i < length; i++) {
	        times[i] = (i - trig_pos) / sampleRate;
	    }
	
	    // 波形を止めます
	    viPrintf(scope, "STOP\n");
	    printf("STOP\n");
	
	    // 波形を読み取ります
	    viPrintf(scope, ":WAVeform:STARt 0\n");
	    printf(":WAVeform:STARt 0\n");
	    viPrintf(scope, ":WAVeform:END %d\n", length - 1);
	    printf(":WAVeform:END %d\n", length - 1);
	    viPrintf(scope, ":WAVeform:FORMat RBYTe\n");
	    printf(":WAVeform:FORMat RBYTe\n");
	    // chの波形を読み取ります
	    viPrintf(scope, ":WAVeform:TRACe %d\n", ch);
	    printf(":WAVeform:TRACe 1\n");
	    double position = 0;
	    viQueryf(scope, ":WAVeform:POSition?\n", "%s %lf", ret, &position);
	    printf(":WAVeform:POSition %f\n", position);
	    double range = 0;
	    viQueryf(scope, ":WAVeform:RANGe?\n", "%s %lf", ret, &range);
	    printf(":WAVeform:RANGe %f\n", range);
	    double offset = 0;
	    viQueryf(scope, ":WAVeform:OFFSet?\n", "%s %lf", ret, &offset);
	    printf(":WAVeform:OFFSet %f\n", offset);
	
	    while (1) {
	        viQueryf(scope, ":STATus:ERRor?\n", "%255t", ret);
	        printf("Error Queue: %s\n", ret);
	        if (ret[0] == '0') break; // "0,\"No error\"" になったら終了
	    }
	
	    viPrintf(scope, ":WAVeform:SEND?\n");
	    printf(":WAVeform:SEND?\n");
	
	    char c = 0;
	    viScanf(scope, "%c", &c);
	    if (c != '#') {
	        viQueryf(scope, ":STATus:ERRor?\n", "%255t", ret);
	        printf("%s", ret);
	        std::exit(EXIT_FAILURE);
	    }
	
	    viScanf(scope, "%c", &c);
	    if (!std::isdigit(c)) {
	        viQueryf(scope, ":STATus:ERRor?\n", "%255t", ret);
	        printf("%s", ret);
	        std::exit(EXIT_FAILURE);
	    }
	    int count = c - '0';
	    for (int i = 0; i < count; ++i) {
	        viScanf(scope, "%c", &c);
	        if (!std::isdigit(c)) {
	            viQueryf(scope, ":STATus:ERRor?\n", "%255t", ret);
	            printf("%s", ret);
	            std::exit(EXIT_FAILURE);
	        }
	    }
	
	    for (int i = 0; i < length; ++i) {
	        viScanf(scope, "%c", &c);
	        voltage[i] = range * (static_cast<unsigned char>(c) - position) / 25.0 + offset;
	    }
	    printf("Finish!\n");
	}
	```

## (追加)課題2
オシロスコープにマイクを接続して、声の波形とそのFFT結果をPCの画面上に表示する。
1. 声の信号成分(周波数帯、最大電圧)を調べ、測定条件(Time/div、Volts/div)を決定する。
2. 無音時と発音時の電圧から最適なトリガー条件を決定する。
3. オシロスコープをシングルトリガーとする。
4. 波形をキャプチャーするプログラムを作成する。
5. FFTの計算をするプログラムを作成する。
6. 上記の結果をグラフにするプログラムを作成する。

