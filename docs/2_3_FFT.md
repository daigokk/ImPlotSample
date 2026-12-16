# 2.3. FFT

## 1. FFTってなに？
- **高速フーリエ変換**のこと。信号処理や周波数解析(スペクトル解析)など、電気系の分野でよく使われます。
- **バラフライ演算**と再帰演算により、高速に周波数解析が可能です。
- [おすすめ解説動画1](https://www.youtube.com/watch?v=fGos3wrKeHY), [おすすめ解説動画2](https://www.youtube.com/watch?v=7hzIhtbxhtM), [原著論文](https://www.cs.jhu.edu/~misha/ReadingSeminar/Papers/Cooley65.pdf)

![Hard copy](./images/signal_fft_01.png)

---

## 2. サンプルプログラム

```cpp
#include <vector>
#include <complex>
void _fft(std::vector<std::complex<double>>& a) {
    int size = a.size();
    if (size <= 1) return;

    // 偶数・奇数に分割 配列のサイズが半分になる！！！
    std::vector<std::complex<double>> even(size / 2), odd(size / 2);
    for (int i = 0; i < size / 2; ++i) {
        even[i] = a[i * 2];
        odd[i] = a[i * 2 + 1];
    }

    // 再帰呼び出し
    _fft(even);
    _fft(odd);

    // 合成: バラフライ演算
    for (int k = 0; k < size / 2; ++k) {
        std::complex<double> t = std::polar(1.0, -2 * PI * k / size) * odd[k];
        a[k] = even[k] + t;
        a[k + size / 2] = even[k] - t;
    }
}

void fft(const int size, const double dt, const double in_array[], double out_array[], double freqs[]) {
    std::vector<std::complex<double>> vec(in_array, in_array + size);
    _fft(vec);
    for (int i = 0; i < size; i++) {
        freqs[i] = i / (dt * size);
        out_array[i] = pow(pow(vec[i].real(), 2) + pow(vec[i].imag(), 2), 0.5) / size;
        if (i != 0 || i != size / 2 - 1 || i != size - 1) out_array[i] *= 2; //最初、真ん中、及び、最後以外は2倍する。
    }
}
```
- アルゴリズム
  1. 信号を偶数番目と奇数番目に分割する。
  2. 再帰的に１を配列サイズが１になるまで適用する。
  3. 偶数番目と奇数番目の結果を**組み合わせる**。
- 6行目の`std::vector<std::complex<double>> even(N / 2), odd(N / 2);`から、入力データ`a`のサイズが2のべき乗であることを期待していることがわかります。なぜなら奇数だと値が失われてしまうからです。
- `std::vector<>`は任意の型の可変長配列を作ることができる、とても便利(例えば、プログラムの途中で配列のサイズを変える、関数に配列とそのサイズを一つの引数で渡すことができる、等)なC++の機能の一つです。
- 13行目で自分自身(`fft`)を呼び出しています。これを**再帰呼び出し**と言います。このような関数を再帰関数と呼びます。
- 最後の`for`ブロックのバラフライ演算とは、`even[k]`と`odd[k]`を使って、回転因子`std::polar(1.0, -2πk/N)`を掛けて、加算と減算で結果を合成しているところを指しています。この「加算・減算・回転因子」の組み合わせが、バタフライの形に似てると言われています。polar関数は複素数を極形式で指定して作る関数です。
  ```
  even[k] ──┐        ┌── a[k]
            ├─ 加算 ─┤
  odd[k]  ──┘        └── a[k + N/2]
  ```
- このサンプルプログラムは、再帰のたびにメモリを確保します。これを改善するアルゴリズム(`in-place`)を使うと、省メモリと高速化が両立できます。若干プログラムが複雑になるのでここではこの程度の紹介にとどめておきますが、`FFT`と`in-place`はセットで覚えておいてください。

---

## 3. 注意点

- 入力データのサイズは2のべき乗でなければいけない。
- FFTの出力は左右(配列前半と後半が)対称になるため、周波数分析に使うのは前半だけ。
- したがって、FFTの出力は0Hzからナイキスト周波数(サンプリング周波数の1/2の周波数、出力の真ん中)までの実数成分と虚数成分。
- 出力の振幅は元のデータより小さくなっているように見える。つまり振幅を求めるには補正が必要(どのような？)。ただしDC成分(両端)とナイキスト成分(真ん中)は補正をせずにそのまま用いる。
- じつは入力も複素数。今回の入力は虚数成分が0の複素数を用いている。
- FFTは入力信号が周期的であると仮定して解析するため、入力信号の両端の値が不連続だと不備がある(どのような？)。
- 二次元に応用すると画像を周波数成分に分解することができる。
- 配列からvectorへの変換
  ```cpp
  std::vector<std::complex<double>> vec(v, v + SIZE);
  ```
- vectprから配列へ変換
  ```cpp
  for (int i = 0; i < SIZE; i++) {
      f[i] = i / (DT * SIZE);
      amp[i] = pow(pow(vec[i].real(), 2) + pow(vec[i].imag(),2), 0.5);
  }
  ```

---

## 4. レポート課題

- レポートタイトル(自動計測実習 FFT)、学籍番号、氏名、図の説明、図番号を記載してください。


1. 1kHz、振幅1V、位相差0度の正弦波の、振幅の周波数スペクトルのグラフを作ってください。
   - 加点例: 矩形波等のグラフと比較する。
     - 正弦波
       
       ![Sine](./images/signal_fft_works_01_sine.svg)
     - 矩形波: $v(t) = \sum_{i=0}^{\infty} \frac{4A}{(2i+1)\pi} \sin\left(2\pi f (2i+1) t\right)$
       
       ![Square](./images/signal_fft_works_02_square.svg)
     - のこぎり波
       
       ![Saw](./images/signal_fft_works_03_saw.svg)
     - 三角波
       
       ![Triangle](./images/signal_fft_works_04_triangle.svg)
1. 入力データの両端の値が不連続(入力信号の測定時間が被測定波形の周期で割り切れない)の場合、どのような影響(どのようなノイズ)が出るのか説明してください。
   - 加点例: ノイズを軽減するWindow関数について調べる・適用する。
1. 入力データのサイズを2のべき乗に限定せず、任意とするための方法を提案してください。
   - 加点例: 提案を実装する。
     - FFTの元になったDFT
       ```cpp
       std::vector<std::complex<double>> DFT(const std::vector<std::complex<double>>& input) {
            int size = input.size();
            std::vector<std::complex<double>> output(size);
        
            for (int k = 0; k < size; ++k) {
                std::complex<double> sum(0.0, 0.0);
                for (int n = 0; n < size; ++n) {
                    double angle = -2.0 * PI * k * n / size;
                    sum += input[n] * std::polar(1.0, angle);
                }
                output[k] = sum;
            }
        
            return output;
        }
       ```
       -  入力データのサイズは任意
       -  FFTと比較して計算時間が長い
1. 逆FFTは周波数スペクトルを入力すると波形を出力します。FFTと逆FFTのコードの違いを指摘してください。
   - 加点例: FFTと逆FFTに周波数スペクトルを入力したときの出力を比較する。
- 逆FFT
    ```cpp
    void ifft(std::vector<std::complex<double>>& a) {
        int size = a.size();
        if (size <= 1) return;
    
        // 偶数・奇数に分割
        std::vector<std::complex<double>> even(size / 2), odd(size / 2);
        for (int i = 0; i < size / 2; ++i) {
            even[i] = a[i * 2];
            odd[i]  = a[i * 2 + 1];
        }
    
        // 再帰呼び出し
        ifft(even);
        ifft(odd);
    
        // 合成（回転因子polarの引数の符号が正）
        for (int k = 0; k < size / 2; ++k) {
            std::complex<double> t = std::polar(1.0, 2 * PI * k / size) * odd[k];
            a[k]       = even[k] + t;
            a[k + size/2] = even[k] - t;
        }
    
        // スケーリング（1/N）
        if (size == a.size()) {
            for (int i = 0; i < size; ++i) {
                a[i] /= size;
            }
        }
    }
    ```

## [参考] Generate waveformに矩形波等の波形を作る機能を追加

    ```cpp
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
        ImGui::Combo("Function", &func, "Sine~\0Square‾_‾_\0Sawtooth/|/|\0Triangle/\\/\\\0");
        ImGui::InputDouble("Frequency (Hz)", &frequency, 100.0, 1000.0, "%.1f");
        ImGui::InputDouble("Amplitude (V)", &amplitude, 0.1, 1.0, "%.2f");
        ImGui::InputDouble("Phase (Deg.)", &phase_deg, 0.1, 1.0, "%.2f");
        ImGui::InputDouble("Noize (V)", &noize, 0.1, 1.0, "%.2f"); // 追加
        if (ImGui::Button("Save")) {
            // ボタンが押されたらここが実行される
            // 波形データ生成
            double times[SIZE] = { 0 }, waveform[SIZE] = { 0 };
            /*** 適切なコードを入力 ***************************************/
            Commands::WaveformParams wfp;
            wfp.amplitude = amplitude;
            wfp.dt = DT;
            wfp.frequency = frequency;
            wfp.noize = noize;
            wfp.phase_deg = phase_deg;
            wfp.size = SIZE;
            if (func == 1) {
                Commands::getSquareWF(&wfp, times, waveform);
            }
            else if (func == 2) {
                Commands::getSawWF(&wfp, times, waveform);
            }
            else if (func == 3)
                Commands::getTriangleWF(&wfp, times, waveform);
            else
                Commands::getSinWF(&wfp, times, waveform);
            /*** ここまで *************************************************/
            // 保存
            /*** 適切なコードを入力 ***************************************/
            if (Commands::saveWaveforms(wfp.size, FILENAME_RAW, times, waveform, 1)) {
                text = "Success.\n";
            }
            else {
                text = "[Error] Failed to open file for writing.\n";
            }
            /*** ここまで *************************************************/
        }
        ImGui::SameLine();
        ImGui::Text(text.c_str());
        // ウィンドウ終了
        ImGui::End();
    }
    ```
