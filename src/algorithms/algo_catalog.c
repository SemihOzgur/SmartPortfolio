#include "algorithms/algo_catalog.h"

static const AlgoGuideEntry kCatalog[ALGO_ID_COUNT] = {
    [ALGO_ID_KNAPSACK_DP] = {
        .id = ALGO_ID_KNAPSACK_DP,
        .name = "0/1 Knapsack (Dinamik Programlama)",
        .module_name = "Modul A - Portfoy Optimizasyonu",
        .paradigm = "Bottom-Up Dinamik Programlama",
        .time_complexity = "O(n * W)",
        .space_complexity = "O(W) deger dizisi + O(n*W/8) bit-matris geri izleme",
        .optimality = "Kesin Optimal (0/1 tam sayi modelde)",
        .explanation =
            "Dinamik Programlama algoritmasi, her varligi butceye dahil etme (AL) ve etmeme (ALMA) "
            "kararlarini karsilastirarak ilerler. Onceki alt problemlerin optimal sonuclarini "
            "dp[w] tablosunda saklayarak ayni hesaplamalari tekrar etmez. Her varlik en fazla bir kez "
            "secilir; kesirli alim yapilmaz. Secilen varliklar 1-bit/hucre karar matrisi ile geriye "
            "dogru tam olarak yeniden olusturulur.",
        .step_example =
            "Ornek: Butce W=10 birim.\n"
            "Varlik A: maliyet=6, getiri=30 | Varlik B: maliyet=5, getiri=22 | Varlik C: maliyet=5, getiri=22.\n"
            "Greedy once A'yi (oran 5.0) alir, kalan 4 birime baska varlik sigmaz -> toplam 30.\n"
            "DP ise dp[10] icin max(A=30, B+C=44) = 44 sonucunu bulur ve B+C kombinasyonunu secer.",
        .pseudocode =
            "function KNAPSACK_01_DP(items[1..n], W):\n"
            "    dp[0..W] = 0\n"
            "    keep[1..n][0..W] = 0   // 1-bit paketlenmis karar matrisi\n"
            "    for i = 1 to n:\n"
            "        for w = W down to weight[i]:\n"
            "            take = dp[w - weight[i]] + value[i]\n"
            "            if take > dp[w]:\n"
            "                dp[w] = take\n"
            "                keep[i][w] = 1\n"
            "    // Geri Izleme (Backtracking)\n"
            "    rem = W; selected = []\n"
            "    for i = n down to 1:\n"
            "        if keep[i][rem] == 1:\n"
            "            selected.append(i)\n"
            "            rem = rem - weight[i]\n"
            "    return dp[W], selected",
        .advantages =
            "- 0/1 kisiti altinda her zaman global olarak kesin optimal cozumu garanti eder.\n"
            "- 1D dp[w] + bit-matris geri izleme ile klasik 2D double tabloya gore ~64x daha az bellek kullanir.\n"
            "- Greedy'nin yerel tuzaklarina (kalan bos kapasite kaybina) dusmez.",
        .disadvantages =
            "- Zaman karmasikligi O(n*W) sozde-polinomdur (pseudo-polynomial); W buyudukce sure ve bellek artar.\n"
            "- Ondalikli fiyatlarin tam sayi birimlere (Delta adimi) olceklenmesini gerektirir.",
        .when_to_use =
            "Varliklar bolunemiyorsa (tam lot/sozlesme alimi), kesin optimal portfoy gerekiyorsa ve "
            "olceklenmis kapasite W makul sinirlardaysa (W <= 200.000) tercih edilir."
    },

    [ALGO_ID_FRACTIONAL_COST] = {
        .id = ALGO_ID_FRACTIONAL_COST,
        .name = "Fractional Knapsack (Greedy - Getiri/Maliyet)",
        .module_name = "Modul A - Portfoy Optimizasyonu",
        .paradigm = "Acgozlu Yaklasim (Greedy)",
        .time_complexity = "O(n log n)",
        .space_complexity = "O(n) siralama tamponu",
        .optimality = "Kesin Optimal (Kesirli modelde)",
        .explanation =
            "Klasik Fractional Knapsack algoritmasi, varliklarin bolunebilir oldugu varsayimiyla "
            "her varligin birim sermaye basina getirisini (Getiri / Maliyet) hesaplar. Varliklar bu "
            "orana gore azalan siralanir ve kalan sermaye en verimli varliktan baslanarak dagitilir. "
            "Son varlik kalan butceye gore kesirli olarak alinabildiginden sermayenin tamami degerlendirilir.",
        .step_example =
            "Ornek: Butce=100.000 TL.\n"
            "1) THYAO: fiyat=40.000, getiri=12.000 (oran=0.30) -> %100 al (kalan 60.000 TL)\n"
            "2) ASELS: fiyat=80.000, getiri=20.000 (oran=0.25) -> %75 kesirli al (60.000 TL -> +15.000 TL)\n"
            "Toplam getiri = 27.000 TL, kullanilmayan sermaye = 0 TL.",
        .pseudocode =
            "function FRACTIONAL_KNAPSACK(items[1..n], B):\n"
            "    for each item i: ratio[i] = value[i] / price[i]\n"
            "    MERGE_SORT_DESC(items, by=ratio)\n"
            "    rem = B; total_return = 0\n"
            "    for each item i in sorted order:\n"
            "        if rem <= 0: break\n"
            "        fraction = min(1.0, rem / max_cost[i])\n"
            "        alloc = fraction * max_cost[i]\n"
            "        total_return += fraction * max_return[i]\n"
            "        rem -= alloc\n"
            "    return total_return",
        .advantages =
            "- Kesirli modelde degisim argumani (exchange argument) ile kesin optimaldir.\n"
            "- O(n log n) zamani sayesinde cok buyuk butce ve on binlerce varlikta milisaniyeler icinde calisir.\n"
            "- Butce kapasitesinden (W) bagimsizdir; olcekleme gerektirmez.",
        .disadvantages =
            "- Sadece varliklarin kesirli olarak bolunebildigi senaryolarda gecerlidir.\n"
            "- 0/1 Knapsack modeliyle farkli matematiksel problem cozer; aradaki fark dogrudan hata orani degildir.",
        .when_to_use =
            "Kripto para, kesirli hisse veya fon payi gibi sermayenin istenen oranda bolunebildigi "
            "piyasalarda maksimum sermaye verimliligi icin kullanilir."
    },

    [ALGO_ID_FRACTIONAL_RISK] = {
        .id = ALGO_ID_FRACTIONAL_RISK,
        .name = "Risk-Duyarli Greedy (Getiri/Risk Sezgiseli)",
        .module_name = "Modul A - Portfoy Optimizasyonu",
        .paradigm = "Acgozlu Sezgisel (Risk-Ayarli Greedy)",
        .time_complexity = "O(n log n)",
        .space_complexity = "O(n) siralama tamponu",
        .optimality = "Sezgisel (Sermaye kisiti altinda optimal degil)",
        .explanation =
            "Bu yaklasim varliklari Getiri / Risk skoruna gore siralayarak birim risk basina en yuksek "
            "getiri sunan varliklara oncelik verir. Klasik Fractional Knapsack'tan (Getiri / Maliyet) "
            "farkli olarak sermaye verimliligi yerine risk-ayarli verimliligi onceliklendirir. Bu iki "
            "yaklasim farkli hedefleri optimize ettigi icin arayuzde ayri olarak gosterilir.",
        .step_example =
            "Ornek: A (fiyat=50.000, getiri=8.000, risk=10 -> oran=800) vs B (fiyat=20.000, getiri=6.000, risk=40 -> oran=150).\n"
            "Getiri/Risk stratejisi daha dusuk riskli A varligina oncelik vererek portfoy riskini dusurur.",
        .pseudocode =
            "function RISK_AWARE_GREEDY(items[1..n], B):\n"
            "    for each item i: ratio[i] = value[i] / risk[i]\n"
            "    MERGE_SORT_DESC(items, by=ratio)\n"
            "    // Sermayeyi en yuksek Getiri/Risk oranindan baslayarak dagit\n"
            "    return allocate_fractionally(items, B)",
        .advantages =
            "- Portfoyun agirlikli ortalama risk skorunu anlamli sekilde dusurur.\n"
            "- O(n log n) hizinda calisir ve yorumlanmasi kolaydir.",
        .disadvantages =
            "- Maliyeti dikkate almadigindan saf butce kisitli toplam getiri acisindan optimal degildir.\n"
            "- Klasik Fractional Knapsack ile karistirilmamalidir.",
        .when_to_use =
            "Maksimum mutlak getiriden ziyade birim risk basina verimliligin (Sharpe benzeri mantik) "
            "oncelikli oldugu muhafazakar portfoy analizlerinde tercih edilir."
    },

    [ALGO_ID_GREEDY_01] = {
        .id = ALGO_ID_GREEDY_01,
        .name = "0/1 Greedy Sezgiseli (Optimalite Acigi Karsilastirmasi)",
        .module_name = "Modul A - Portfoy Optimizasyonu",
        .paradigm = "Acgozlu Sezgisel (0/1 Kisitli)",
        .time_complexity = "O(n log n)",
        .space_complexity = "O(n) siralama tamponu",
        .optimality = "Sezgisel (Optimalite Acigi >= %0)",
        .explanation =
            "0/1 Knapsack problemi uzerinde adil bir Greedy vs DP karsilastirmasi yapmak icin gelistirilmistir. "
            "Varliklari Getiri/Maliyet oranina gore siralar ve kesirli alim yapmadan kalan butceye sigan "
            "varliklari secer. Elde edilen sonuc, ayni 0/1 kisitlari altindaki optimal DP sonucuyla "
            "karsilastirilarak Optimalite Acigi (%) hesaplanir.",
        .step_example =
            "Optimalite Acigi (%) = ((Optimal DP Getirisi - 0/1 Greedy Getirisi) / Optimal DP Getirisi) * 100.\n"
            "Ornek: DP=10.200 TL, Greedy=9.180 TL ise Optimalite Acigi = %10.00.",
        .pseudocode =
            "function GREEDY_01_HEURISTIC(items[1..n], B):\n"
            "    for each item i: ratio[i] = value[i] / price[i]\n"
            "    MERGE_SORT_DESC(items, by=ratio)\n"
            "    rem = B; total_return = 0\n"
            "    for each item i in sorted order:\n"
            "        if price[i] <= rem:\n"
            "            select(i); rem -= price[i]; total_return += value[i]\n"
            "    return total_return",
        .advantages =
            "- O(n log n) hizinda cok hizli yaklasik cozum uretir.\n"
            "- Kapasite W cok buyuk oldugunda DP'ye karsi pratik bir alternatif sunar.",
        .disadvantages =
            "- 0/1 probleminde global optimali garanti etmez; yuksek maliyetli tek bir varlik secimi "
            "daha karli kombinasyonlari disarida birakabilir.",
        .when_to_use =
            "Cok buyuk veri/kapasitelerde hizli yaklasik cozum gerektiginde veya DP'nin optimalite "
            "degerini deneysel olarak kanitlamak icin baz cizgisi (baseline) olarak kullanilir."
    },

    [ALGO_ID_KADANE] = {
        .id = ALGO_ID_KADANE,
        .name = "Kadane Algoritmasi (Maksimum Alt Dizi)",
        .module_name = "Modul B - Maksimum Kazanc Penceresi",
        .paradigm = "Lineer Dinamik Programlama",
        .time_complexity = "O(n)",
        .space_complexity = "O(1)",
        .optimality = "Kesin Optimal",
        .explanation =
            "Kadane algoritmasi, tarihsel fiyat farklari dizisinde (d[k] = p[k+1] - p[k]) maksimum "
            "toplamli bitisik alt diziyi tek geciste bulur. Her adimda onceki alt diziyi surdurmek "
            "(current_sum + d[i]) ile mevcut gunden yeni bir alt dizi baslatmak (d[i]) arasinda "
            "optimal secim yapar.",
        .step_example =
            "Fiyatlar: [100, 105, 98, 110, 120, 115, 130, 125]\n"
            "Farklar:  [+5, -7, +12, +10, -5, +15, -5]\n"
            "Kadane taramasi: Gun 2 (98 TL) -> Gun 6 (130 TL) araliginda (+12+10-5+15) = +32 TL maksimum kazanc bulur.",
        .pseudocode =
            "function KADANE(diffs[0..n-1]):\n"
            "    cur_sum = best_sum = diffs[0]\n"
            "    cur_start = best_start = best_end = 0\n"
            "    for i = 1 to n - 1:\n"
            "        if diffs[i] > cur_sum + diffs[i]:\n"
            "            cur_sum = diffs[i]; cur_start = i\n"
            "        else:\n"
            "            cur_sum = cur_sum + diffs[i]\n"
            "        if cur_sum > best_sum:\n"
            "            best_sum = cur_sum; best_start = cur_start; best_end = i\n"
            "    return (buy=best_start, sell=best_end + 1, profit=best_sum)",
        .advantages =
            "- Asimptotik olarak mumkun olan en iyi O(n) zaman ve O(1) ek bellek karmasikligina sahiptir.\n"
            "- Tek gecisli (online/streaming) veri akislarina uygundur.",
        .disadvantages =
            "- Tek bir al-sat islemi varsayar (coklu islem icin farkli DP durumu gerekir).\n"
            "- Oransal komisyonlar fark dizisinin saf toplamsal yapisini degistirir.",
        .when_to_use =
            "Tarihsel fiyat serilerinde en karli tek alim-satim penceresini en yuksek hiz ve en dusuk "
            "bellek tuketimiyle bulmak icin her zaman ilk tercihtir."
    },

    [ALGO_ID_DIVIDE_CONQUER] = {
        .id = ALGO_ID_DIVIDE_CONQUER,
        .name = "Divide & Conquer (Maksimum Alt Dizi)",
        .module_name = "Modul B - Maksimum Kazanc Penceresi",
        .paradigm = "Bol ve Yonet (Divide and Conquer)",
        .time_complexity = "O(n log n)",
        .space_complexity = "O(log n) cagri yigini",
        .optimality = "Kesin Optimal (Kadane ile birebir ayni toplam)",
        .explanation =
            "Fark dizisini ortadan ikiye boler. Maksimum kazanc penceresi ya tamamen sol yarida, "
            "ya tamamen sag yarida, ya da orta noktadan (mid) gecen bir aralikta olmalidir. "
            "Sol ve sag alt problemler ozyinelemeli cozulur, orta gecis O(n) zamanda taranir ve "
            "uc adayin en buyugu birlestirilir: T(n) = 2T(n/2) + O(n) = O(n log n).",
        .step_example =
            "Dizi [0..6] -> Sol [0..3] ve Sag [4..6] olarak bolunur.\n"
            "Ortadan gecen tarama mid=3'ten sola ve 4'ten saga gider.\n"
            "max(Sol, Sag, Orta) secilerek Kadane ile ayni +32 TL sonucu dogrulanir.",
        .pseudocode =
            "function MAX_SUBARRAY_DC(diffs, low, high):\n"
            "    if low == high: return (low, high, diffs[low])\n"
            "    mid = low + (high - low) / 2\n"
            "    left  = MAX_SUBARRAY_DC(diffs, low, mid)\n"
            "    right = MAX_SUBARRAY_DC(diffs, mid + 1, high)\n"
            "    cross = MAX_CROSSING(diffs, low, mid, high)\n"
            "    return max_by_sum(left, right, cross)",
        .advantages =
            "- Bol-ve-yonet paradigmasini ve Master Teoremini (O(n log n)) net bicimde gosterir.\n"
            "- Sol ve sag alt problemler birbirinden bagimsiz oldugundan paralellestirmeye uygundur.\n"
            "- Kadane sonuclarinin bagimsiz capraz dogrulamasi icin mukemmeldir.",
        .disadvantages =
            "- Kadane'ye gore ek log(n) carpanina ve O(log n) ozyineleme yiginina sahiptir.\n"
            "- Buyuk veri setlerinde Kadane'den gozle gorulur olcude yavastir.",
        .when_to_use =
            "Akademik karsilastirma, bagimsiz sonuc dogrulama veya paralel/dagitik aralik "
            "sorgularinin (Segment Tree) temelini olusturma amaciyla kullanilir."
    },

    [ALGO_ID_MERGE_SORT] = {
        .id = ALGO_ID_MERGE_SORT,
        .name = "Merge Sort (Kararli Siralama)",
        .module_name = "Modul C - Siralama Algoritmalari",
        .paradigm = "Bol ve Yonet (Kararli / Stable)",
        .time_complexity = "O(n log n) (En iyi, Ortalama, En kotu)",
        .space_complexity = "O(n) ek tampon + O(log n) cagri yigini",
        .optimality = "Karsilastirma tabanli alt sinir O(n log n)",
        .explanation =
            "Diziyi tek elemanli parcalara boler ve siralanmis komsu alt dizileri tek seferde ayrilan "
            "O(n) yardimci tamponda birlestirir. Esit anahtarli finansal kayitlarda sol yaridaki "
            "elemani once aldigi icin kararli (stable) siralama ozelligini korur.",
        .step_example =
            "Kayitlar: [40, 15, 30, 15'] -> Bol: [40,15] ve [30,15'] -> Sirala: [15,40] ve [15',30]\n"
            "Birlestir: [15, 15', 30, 40] (15 ve 15' goreceli sirasi bozulmadi).",
        .pseudocode =
            "function MERGE_SORT(A, aux, left, right):\n"
            "    if left >= right: return\n"
            "    mid = left + (right - left) / 2\n"
            "    MERGE_SORT(A, aux, left, mid)\n"
            "    MERGE_SORT(A, aux, mid + 1, right)\n"
            "    MERGE(A, aux, left, mid, right) // <= ile kararli birlestirme",
        .advantages =
            "- En kotu durumda bile kesin O(n log n) performans garantisi verir (kotu veri tuzagi yok).\n"
            "- Kararlidir (stable): coklu kritere gore finansal siralamalarda onceki duzeni bozmaz.",
        .disadvantages =
            "- O(n) ek bellek gerektirir (50.000 Asset kaydi icin ~6 MB ek tampon).\n"
            "- Yardimci dizi kopyalamalari nedeniyle onbellek (cache) verimliligi Quick Sort'tan dusuk olabilir.",
        .when_to_use =
            "Kararlilik kritikse (orn. once tarihe sonra riske gore siralama) veya en kotu durum "
            "gecikmesinin kesin olarak sinirlanmasi gerekiyorsa tercih edilir."
    },

    [ALGO_ID_QUICK_SORT] = {
        .id = ALGO_ID_QUICK_SORT,
        .name = "Quick Sort (3-Yollu Partition + Median-of-Three)",
        .module_name = "Modul C - Siralama Algoritmalari",
        .paradigm = "Bol ve Yonet (Yerinde / In-Place)",
        .time_complexity = "Ortalama O(n log n), En kotu O(n^2)",
        .space_complexity = "O(log n) cagri yigini, O(1) ek heap",
        .optimality = "Pratikte en hizli yerinde siralama",
        .explanation =
            "Bir pivot elemani secer ve diziyi pivottan kucuk, pivota esit ve pivottan buyuk bolgelere "
            "yerinde (in-place) ayirir (3-yollu Dutch National Flag partition). Median-of-Three veya "
            "Random Pivot secimiyle sirali verideki O(n^2) riskini azaltir; kucuk alt parcaya once "
            "ozyineleme yaparak yigin derinligini en kotu durumda bile O(log n) ile sinirlar.",
        .step_example =
            "Dizi: [35, 10, 50, 20, 30] -> Median-of-Three pivot=30.\n"
            "Partition sonrasi: [10, 20] | [30] | [50, 35] -> pivot kesin konumuna yerlesir.",
        .pseudocode =
            "function QUICK_SORT(A, low, high):\n"
            "    while low < high:\n"
            "        pivot = SELECT_PIVOT(A, low, high) // Median3 veya Random\n"
            "        (lt, gt) = PARTITION_3WAY(A, low, high, pivot)\n"
            "        if (lt - low) < (high - gt):\n"
            "            QUICK_SORT(A, low, lt - 1); low = gt + 1\n"
            "        else:\n"
            "            QUICK_SORT(A, gt + 1, high); high = lt - 1",
        .advantages =
            "- Ek heap bellegi kullanmaz (0 byte aux heap) ve mukemmel CPU cache lokalitesine sahiptir.\n"
            "- 3-yollu partition tekrarli degerlerde ustun performans saglar.\n"
            "- Buyuk veri setlerinde (50.000+) ortalama calisma suresinde genellikle Merge Sort'tan hizlidir.",
        .disadvantages =
            "- Kararli (stable) degildir.\n"
            "- Kotu pivot stratejisinde (orn. sirali dizide son eleman pivotu) O(n^2) zamana dusebilir.",
        .when_to_use =
            "Bellek kisitli sistemlerde, buyuk finansal kayitlarin tek kritere gore en yuksek hizda "
            "siralanmasinda ve kararlilik zorunlu degilse tercih edilir."
    }
};

const AlgoGuideEntry *sp_algo_catalog_get(AlgoId id) {
    if ((int)id < 0 || id >= ALGO_ID_COUNT) {
        return NULL;
    }
    return &kCatalog[id];
}

size_t sp_algo_catalog_count(void) {
    return (size_t)ALGO_ID_COUNT;
}
