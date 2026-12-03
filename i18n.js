// ElderCat Bilingual Switcher (ID / EN)
(function () {
    const DICT = {
        id: {
            // Nav & HUD
            nav_dashboard: "DASHBOARD",
            nav_status: "STATUS",
            nav_riwayat: "RIWAYAT",
            nav_pengaturan: "PENGATURAN",
            nav_tentang: "TENTANG",
            nav_about_mobile: "APA ITU ELDERCAT?",
            hud_porsi: "PORSI:",
            hud_online: "ONLINE",
            hud_offline: "OFFLINE",
            hud_sync: "SYNC",
            hud_menu: "MENU",

            // Dashboard info bar & banner
            info_short: "Pemberi pakan kucing pintar IoT dengan sensor anti-sisa makanan.",
            info_more: "MAU TAU LEBIH BANYAK? →",
            interlock_title: "PERINGATAN! SISA MAKANAN MASIH ADA DI MANGKOK — BUANG MAKANAN LAMA DULU!",
            interlock_desc_pre: "Tombol pemberian makan dikunci otomatis oleh sensor ultrasonik HC-SR04 (Jarak:",
            interlock_desc_mid: "cm ≤ Ambang:",

            // Dashboard main card
            main_ctrl_title: "KONTROL PAKAN UTAMA",
            state_loading: "MEMUAT...",
            state_locked: "TERKUNCI",
            state_ready: "SIAP PAKAN",
            prompt_default: "AYOOO KASIH MAKAN KUCINGMU!",
            prompt_named: 'AYOOO KASIH MAKAN "{name}"!',
            btn_checking: "MEMERIKSA SENSOR...",
            btn_locked: "TERKUNCI (SISA PAKAN)",
            btn_feed_default: "BERI MAKAN SEKARANG",
            btn_feed_named: 'KASIH MAKAN "{name}"',
            helper_init: "Menghubungkan ke sensor ultrasonik HC-SR04...",
            helper_locked: "Buang sisa makanan lama terlebih dahulu untuk membuka kunci.",
            helper_empty_default: "Mangkok kosong! Klik tombol makanan untuk menuangkan pakan.",
            helper_empty_named: 'Mangkok kosong! Klik tombol untuk kasih makan "{name}".',
            motor_label: "Motor: Servo Kincir MG996R",
            ayunan_label: "Ayunan:",
            nama_prefix: "NAMA:",
            feed_ok_default: "1-UP! PERINTAH PAKAN TERKIRIM KE SUPABASE!",
            feed_ok_named: '1-UP! "{name}" SUDAH DIKASIH MAKAN!',
            feed_err: "GAGAL MENGIRIM PERINTAH KE SUPABASE!",

            // Dashboard bowl & power cards
            bowl_card_title: "STATUS MANGKOK (HC-SR04)",
            bowl_loading: "MEMUAT...",
            bowl_reading: "Membaca data...",
            bowl_leftover_title: "SISA MAKANAN TERDETEKSI",
            bowl_leftover_desc: "Mangkok masih terisi (wajib dibersihkan)",
            bowl_empty_title: "MANGKOK KOSONG",
            bowl_empty_desc: "Bersih & siap menerima porsi baru",
            sensor_dist_label: "JARAK SENSOR",
            threshold_label: "AMBANG BATAS",
            power_card_title: "DAYA & PERANGKAT",
            detail_link: "DETAIL →",
            bat_label: "Baterai Li-ion 18650:",
            interlock_label: "Interlock Keamanan:",
            interlock_standby: "STANDBY",
            interlock_locked: "TERKUNCI",
            interlock_open: "AMAN (TERBUKA)",

            // Dashboard schedule
            sched_title: "JADWAL MAKAN OTOMATIS HARIAN",
            sched_sub: "Atur waktu pakan otomatis (Pagi, Siang, Sore, Malam) ke Supabase",
            sched_save: "SIMPAN JADWAL",
            sched_saved: "JADWAL OTOMATIS BERHASIL DISIMPAN KE SUPABASE!",
            sched_pagi: "PAGI",
            sched_siang: "SIANG",
            sched_sore: "SORE",
            sched_malam: "MALAM",
            sched_active: "Aktif",

            // Welcome modal
            modal_title: "INFO & PERHATIAN!",
            modal_p1: "Halo! Selamat datang di <strong>ElderCat — Smart Cat Feeder</strong>.",
            modal_p2: "Saat ini web dan alat prototipe kami masih dalam tahap pengembangan, sehingga <strong>masih banyak kendala</strong> yang mungkin ditemui, antara lain:",
            modal_li1: "Koneksi & pembacaan sensor ESP32 kadang belum stabil.",
            modal_li2: "Beberapa fitur jadwal otomatis, riwayat, dan notifikasi masih dalam tahap uji coba.",
            modal_li3: "Tampilan atau data bisa berubah sewaktu-waktu saat perbaikan.",
            modal_cat_q: "SIAPA NAMA KUCING KAMU?",
            modal_cat_hint: 'Nanti tombol pakan akan bertuliskan <strong>BERI MAKAN "[NAMA KUCING]"</strong>.',
            modal_cat_ph: "cth: Mochi / Oyen",
            modal_sup_title: "DUKUNG PROYEK ELDERCAT (PKE UNS):",
            modal_sup_desc: "Beri dukungan <strong>1-UP</strong> untuk menyemangati tim kami, atau kenalan dengan tim pembuatnya!",
            modal_sup_btn: "KIRIM 1-UP SUPPORT ♥",
            modal_team_btn: "LIHAT TIM PKE",
            modal_sup_thanks: "TERIMA KASIH ATAS DUKUNGANNYA! +1 UP!",
            modal_btn_support: "PILIHAN SUPPORT ♥",
            modal_btn_ok: "MENGERTI & LANJUT →",

            // Status page
            st_bat_title: "BATERAI LI-ION 18650",
            st_bat_desc: "Sumber daya utama modul ESP32 & Servo. Isi ulang daya jika nyawa tersisa 1 hati (< 20%).",
            st_wifi_title: "WI-FI & KONEKSI ESP32",
            st_wifi_server: "Status Server:",
            st_wifi_ssid: "SSID Jaringan:",
            st_wifi_rssi: "Kekuatan Sinyal (RSSI):",
            st_wifi_mcu: "Mikrokontroler:",
            st_conn_ok: "TERHUBUNG",
            st_conn_err: "TERPUTUS",
            st_conn_ok_desc: "Terhubung (Real-time)",
            st_conn_err_desc: "Terputus",
            st_bat_low: "LEMAH",
            st_bat_normal: "NORMAL",
            st_us_title: "SENSOR ULTRASONIK HC-SR04",
            st_us_read: "PEMBACAAN JARAK",
            st_us_thresh: "AMBANG INTERLOCK",
            st_us_wait: "Menunggu pembacaan jarak mangkok...",
            st_us_leftover_badge: "ADA SISA",
            st_us_empty_badge: "KOSONG",
            st_servo_title: "SERVO KINCIR MG996R",
            st_servo_standby: "SIAGA (STANDBY)",
            st_servo_standby_desc: "Siap berputar saat tombol pakan ditekan.",
            st_servo_locked: "TERKUNCI (INTERLOCK)",
            st_servo_locked_desc: "Motor dikunci sampai sisa makanan di mangkok dibuang.",
            st_servo_active: "MEMUTAR KINCIR...",
            st_servo_active_desc: "Perintah pakan aktif, menuangkan pakan ke mangkok.",
            st_servo_cal: "Kalibrasi Ayunan per Porsi:",
            st_swing_unit: "Ayunan",

            // Riwayat page
            rw_title: "LOG PEMBERIAN PAKAN & PERINGATAN SISA",
            rw_sub: "Catatan aktivitas langsung dari Supabase (eldercat_riwayat)",
            rw_all: "SEMUA",
            rw_feed: "PAKAN",
            rw_leftover: "SISA MAKANAN",
            rw_reset: "RESET PORSI",
            rw_reset_ok: "HITUNGAN PORSI ATAS BERHASIL DIRESET KE x00! DATA RIWAYAT TETAP TERSIMPAN.",
            rw_col_time: "TANGGAL / WAKTU",
            rw_col_cat: "KATEGORI",
            rw_col_desc: "KETERANGAN",
            rw_col_dist: "JARAK",
            rw_col_stat: "STATUS",
            rw_loading: "Memuat riwayat dari Supabase...",
            rw_empty: "Belum ada catatan log untuk kategori ini.",
            rw_badge_feed: "BERI PAKAN",
            rw_badge_warn: "PERINGATAN SISA",

            // Pengaturan page
            pg_saved: "PENGATURAN BERHASIL DISIMPAN KE SUPABASE & LOKAL!",
            pg_cal_title: "KALIBRASI SENSOR & KINCIR PAKAN",
            pg_ambang_lbl: "AMBANG JARAK SISA PAKAN (CM)",
            pg_ambang_desc: "Jika jarak sensor HC-SR04 ≤ nilai ini, tombol makan dikunci (default: 11 cm).",
            pg_ayunan_lbl: "JUMLAH AYUNAN KINCIR / PORSI",
            pg_ayunan_desc: "Jumlah putaran/ayunan motor servo MG996R setiap 1x pemberian pakan.",
            pg_tg_title: "NOTIFIKASI BOT TELEGRAM",
            pg_tg_active: "AKTIF",
            pg_tg_token: "TELEGRAM BOT TOKEN",
            pg_tg_chatid: "TELEGRAM CHAT ID PENERIMA",
            pg_save_btn: "SIMPAN PENGATURAN",

            // Tentang page
            tb_badge: "APA ITU ELDERCAT?",
            tb_hero_title: "ELDERCAT — SMART CAT FEEDER BERBASIS IOT",
            tb_hero_desc: "ElderCat adalah alat pemberi pakan kucing otomatis berbasis mikrokontroler ESP32 dan Supabase yang bisa dikontrol dari HP maupun komputer, dilengkapi sensor anti-sisa makanan agar pakan anabul selalu bersih dan higienis.",
            tb_f1_title: "INTERLOCK ANTI SISA PAKAN",
            tb_f1_desc: "Sensor ultrasonik <strong>HC-SR04</strong> terus memantau isi mangkok. Jika makanan lama masih tersisa (≤ ambang batas cm), tombol pemberian makan otomatis <strong>terkunci</strong> supaya makanan baru tidak menumpuk dan menjadi basi.",
            tb_f2_title: "KONTROL MANUAL & JADWAL",
            tb_f2_desc: "Tekan tombol makanan di Dashboard untuk menuangkan pakan seketika dari mana saja, atau atur <strong>jadwal otomatis harian</strong> (Pagi, Siang, Sore, Malam) agar kucing tetap makan tepat waktu.",
            tb_f3_title: "SERVO KINCIR & BATERAI 18650",
            tb_f3_desc: "Takaran pakan digerakkan oleh <strong>Servo Kincir MG996R</strong> yang jumlah ayunannya bisa dikalibrasi di Pengaturan, serta ditenagai baterai <strong>Li-ion 18650</strong> dengan indikator nyawa Mario di halaman Status.",
            tb_f4_title: "RIWAYAT REAL-TIME & TELEGRAM",
            tb_f4_desc: "Setiap pemberian pakan dan peringatan sisa makanan tercatat otomatis ke <strong>Supabase</strong> dan dapat dipantau di halaman Riwayat, lengkap dengan dukungan notifikasi Bot Telegram.",
            tb_pke_title: "TENTANG PROYEK & KELOMPOK PKE",
            tb_pke_bg_title: "LATAR BELAKANG PROYEK",
            tb_pke_bg_desc: "Proyek <strong>ElderCat — Smart Cat Feeder</strong> ini dikembangkan oleh kelompok PKE <strong>Program Studi Teknik Elektro, Fakultas Teknik, Universitas Sebelas Maret (UNS) Surakarta (2026)</strong>. Masalah yang sering dialami pemilik kucing saat bepergian bukan hanya telat memberi makan, tetapi juga makanan lama yang menumpuk dan menjadi basi jika terus ditambah. Oleh karena itu, kami merancang sistem pemberi pakan berbasis <strong>ESP32</strong> dan <strong>Supabase</strong> yang dilengkapi pengaman otomatis (interlock) menggunakan sensor ultrasonik <strong>HC-SR04</strong> serta kincir servo <strong>MG996R</strong>.",
            tb_team_title: "TIM KELOMPOK PKE — TEKNIK ELEKTRO UNS",
            tb_uni: "Program Studi Teknik Elektro • Fakultas Teknik • Universitas Sebelas Maret • Surakarta 2026",
            tb_back_btn: "← KEMBALI KE KONTROL PAKAN"
        },
        en: {
            // Nav & HUD
            nav_dashboard: "DASHBOARD",
            nav_status: "STATUS",
            nav_riwayat: "HISTORY",
            nav_pengaturan: "SETTINGS",
            nav_tentang: "ABOUT",
            nav_about_mobile: "WHAT IS ELDERCAT?",
            hud_porsi: "PORTION:",
            hud_online: "ONLINE",
            hud_offline: "OFFLINE",
            hud_sync: "SYNC",
            hud_menu: "MENU",

            // Dashboard info bar & banner
            info_short: "IoT smart cat feeder with an anti-leftover food sensor.",
            info_more: "WANT TO KNOW MORE? →",
            interlock_title: "WARNING! LEFTOVER FOOD IS STILL IN THE BOWL — CLEAR OLD FOOD FIRST!",
            interlock_desc_pre: "Feed button is automatically locked by the HC-SR04 ultrasonic sensor (Distance:",
            interlock_desc_mid: "cm ≤ Threshold:",

            // Dashboard main card
            main_ctrl_title: "MAIN FEEDER CONTROL",
            state_loading: "LOADING...",
            state_locked: "LOCKED",
            state_ready: "READY",
            prompt_default: "LET'S FEED YOUR CAT!",
            prompt_named: 'LET\'S FEED "{name}"!',
            btn_checking: "CHECKING SENSOR...",
            btn_locked: "LOCKED (LEFTOVER)",
            btn_feed_default: "FEED NOW",
            btn_feed_named: 'FEED "{name}"',
            helper_init: "Connecting to HC-SR04 ultrasonic sensor...",
            helper_locked: "Remove leftover food from the bowl first to unlock.",
            helper_empty_default: "Bowl is empty! Tap the food button to dispense.",
            helper_empty_named: 'Bowl is empty! Tap the button to feed "{name}".',
            motor_label: "Motor: MG996R Paddle Servo",
            ayunan_label: "Swings:",
            nama_prefix: "NAME:",
            feed_ok_default: "1-UP! FEED COMMAND SENT TO SUPABASE!",
            feed_ok_named: '1-UP! "{name}" HAS BEEN FED!',
            feed_err: "FAILED TO SEND COMMAND TO SUPABASE!",

            // Dashboard bowl & power cards
            bowl_card_title: "BOWL STATUS (HC-SR04)",
            bowl_loading: "LOADING...",
            bowl_reading: "Reading data...",
            bowl_leftover_title: "LEFTOVER FOOD DETECTED",
            bowl_leftover_desc: "Bowl still has food (needs cleaning)",
            bowl_empty_title: "BOWL IS EMPTY",
            bowl_empty_desc: "Clean & ready for a fresh portion",
            sensor_dist_label: "SENSOR DIST",
            threshold_label: "THRESHOLD",
            power_card_title: "POWER & DEVICE",
            detail_link: "DETAILS →",
            bat_label: "Li-ion 18650 Battery:",
            interlock_label: "Safety Interlock:",
            interlock_standby: "STANDBY",
            interlock_locked: "LOCKED",
            interlock_open: "SAFE (UNLOCKED)",

            // Dashboard schedule
            sched_title: "DAILY AUTO-FEEDING SCHEDULE",
            sched_sub: "Set automatic feeding times (Morning, Noon, Afternoon, Night) to Supabase",
            sched_save: "SAVE SCHEDULE",
            sched_saved: "AUTO SCHEDULE SAVED TO SUPABASE!",
            sched_pagi: "MORNING",
            sched_siang: "NOON",
            sched_sore: "AFTERNOON",
            sched_malam: "NIGHT",
            sched_active: "Active",

            // Welcome modal
            modal_title: "INFO & NOTICE!",
            modal_p1: "Hello! Welcome to <strong>ElderCat — Smart Cat Feeder</strong>.",
            modal_p2: "Our web & prototype device are still under active development, so <strong>several issues may still occur</strong>, such as:",
            modal_li1: "ESP32 Wi-Fi connection & sensor readings may occasionally be unstable.",
            modal_li2: "Some auto-schedule, history, and notification features are still in testing.",
            modal_li3: "Layout or data may change at any time during improvements.",
            modal_cat_q: "WHAT IS YOUR CAT'S NAME?",
            modal_cat_hint: 'The feed button will display <strong>FEED "[CAT NAME]"</strong>.',
            modal_cat_ph: "e.g. Mochi / Ginger",
            modal_sup_title: "SUPPORT ELDERCAT PROJECT (PKE UNS):",
            modal_sup_desc: "Send a <strong>1-UP</strong> boost to cheer on our team, or meet the creators!",
            modal_sup_btn: "SEND 1-UP SUPPORT ♥",
            modal_team_btn: "MEET PKE TEAM",
            modal_sup_thanks: "THANK YOU FOR YOUR SUPPORT! +1 UP!",
            modal_btn_support: "SUPPORT OPTIONS ♥",
            modal_btn_ok: "GOT IT & CONTINUE →",

            // Status page
            st_bat_title: "LI-ION 18650 BATTERY",
            st_bat_desc: "Main power for ESP32 & Servo. Recharge when only 1 Mario heart remains (< 20%).",
            st_wifi_title: "ESP32 WI-FI & CONNECTION",
            st_wifi_server: "Server Status:",
            st_wifi_ssid: "Wi-Fi SSID:",
            st_wifi_rssi: "Signal Strength (RSSI):",
            st_wifi_mcu: "Microcontroller:",
            st_conn_ok: "CONNECTED",
            st_conn_err: "DISCONNECTED",
            st_conn_ok_desc: "Connected (Real-time)",
            st_conn_err_desc: "Disconnected",
            st_bat_low: "LOW",
            st_bat_normal: "NORMAL",
            st_us_title: "HC-SR04 ULTRASONIC SENSOR",
            st_us_read: "DISTANCE READING",
            st_us_thresh: "INTERLOCK THRESHOLD",
            st_us_wait: "Waiting for bowl distance reading...",
            st_us_leftover_badge: "LEFTOVER",
            st_us_empty_badge: "EMPTY",
            st_servo_title: "MG996R PADDLE SERVO",
            st_servo_standby: "STANDBY",
            st_servo_standby_desc: "Ready to rotate when the feed button is pressed.",
            st_servo_locked: "LOCKED (INTERLOCK)",
            st_servo_locked_desc: "Motor locked until leftover food in the bowl is cleared.",
            st_servo_active: "ROTATING PADDLE...",
            st_servo_active_desc: "Feed command active, dispensing food into the bowl.",
            st_servo_cal: "Calibrated Swings per Portion:",
            st_swing_unit: "Swings",

            // Riwayat page
            rw_title: "FEEDING LOGS & LEFTOVER ALERTS",
            rw_sub: "Live activity records from Supabase (eldercat_riwayat)",
            rw_all: "ALL",
            rw_feed: "FEEDING",
            rw_leftover: "LEFTOVER",
            rw_reset: "RESET PORTION",
            rw_reset_ok: "TOP PORTION COUNTER RESET TO x00! ALL HISTORY LOGS REMAIN SAFE.",
            rw_col_time: "DATE / TIME",
            rw_col_cat: "CATEGORY",
            rw_col_desc: "DESCRIPTION",
            rw_col_dist: "DISTANCE",
            rw_col_stat: "STATUS",
            rw_loading: "Loading history from Supabase...",
            rw_empty: "No log entries found for this category.",
            rw_badge_feed: "FEEDING",
            rw_badge_warn: "LEFTOVER ALERT",

            // Pengaturan page
            pg_saved: "SETTINGS SAVED TO SUPABASE & LOCAL STORAGE!",
            pg_cal_title: "SENSOR & PADDLE CALIBRATION",
            pg_ambang_lbl: "LEFTOVER DISTANCE THRESHOLD (CM)",
            pg_ambang_desc: "If HC-SR04 distance ≤ this value, the feed button locks (default: 11 cm).",
            pg_ayunan_lbl: "PADDLE SWINGS PER PORTION",
            pg_ayunan_desc: "Number of MG996R servo swings per single feeding.",
            pg_tg_title: "TELEGRAM BOT NOTIFICATIONS",
            pg_tg_active: "ACTIVE",
            pg_tg_token: "TELEGRAM BOT TOKEN",
            pg_tg_chatid: "RECIPIENT TELEGRAM CHAT ID",
            pg_save_btn: "SAVE SETTINGS",

            // Tentang page
            tb_badge: "WHAT IS ELDERCAT?",
            tb_hero_title: "ELDERCAT — IOT SMART CAT FEEDER",
            tb_hero_desc: "ElderCat is an automatic cat feeder powered by ESP32 and Supabase that can be controlled from any phone or computer, equipped with an anti-leftover sensor so your cat's food stays fresh and hygienic.",
            tb_f1_title: "ANTI-LEFTOVER INTERLOCK",
            tb_f1_desc: "The <strong>HC-SR04</strong> ultrasonic sensor monitors the bowl. If old food remains (≤ threshold cm), the feed button automatically <strong>locks</strong> so fresh food never piles on top of stale food.",
            tb_f2_title: "MANUAL CONTROL & SCHEDULE",
            tb_f2_desc: "Press the food button on the Dashboard to dispense anytime from anywhere, or set <strong>daily auto-feeding schedules</strong> (Morning, Noon, Afternoon, Night).",
            tb_f3_title: "PADDLE SERVO & 18650 BATTERY",
            tb_f3_desc: "Portions are dispensed by an <strong>MG996R Paddle Servo</strong> (swings calibrated in Settings) and powered by a <strong>Li-ion 18650</strong> battery with Mario heart indicators on the Status page.",
            tb_f4_title: "REAL-TIME HISTORY & TELEGRAM",
            tb_f4_desc: "Every feeding and leftover warning is logged automatically to <strong>Supabase</strong> and viewable on the History page, with Telegram Bot notification support.",
            tb_pke_title: "ABOUT THE PROJECT & PKE TEAM",
            tb_pke_bg_title: "PROJECT BACKGROUND",
            tb_pke_bg_desc: "<strong>ElderCat — Smart Cat Feeder</strong> was developed by the PKE team from <strong>Electrical Engineering, Faculty of Engineering, Universitas Sebelas Maret (UNS), Surakarta (2026)</strong>. Pet owners away from home risk both missed meals and stale leftover food piling up. We built an <strong>ESP32</strong> &amp; <strong>Supabase</strong> feeder with an automatic <strong>HC-SR04</strong> ultrasonic safety interlock and <strong>MG996R</strong> paddle servo.",
            tb_team_title: "PKE TEAM — ELECTRICAL ENGINEERING UNS",
            tb_uni: "Electrical Engineering • Faculty of Engineering • Universitas Sebelas Maret • Surakarta 2026",
            tb_back_btn: "← BACK TO FEEDER CONTROL"
        }
    };

    window.getLang = function () {
        const saved = localStorage.getItem('eldercat_lang');
        return saved === 'en' ? 'en' : 'id';
    };

    window.t = function (key, vars) {
        const lang = window.getLang();
        let str = (DICT[lang] && DICT[lang][key]) || DICT.id[key] || key;
        if (vars) {
            Object.keys(vars).forEach((k) => {
                str = str.replaceAll(`{${k}}`, vars[k]);
            });
        }
        return str;
    };

    window.applyTranslations = function () {
        const lang = window.getLang();
        document.documentElement.lang = lang;

        document.querySelectorAll('[data-i18n]').forEach((el) => {
            const key = el.getAttribute('data-i18n');
            el.innerText = window.t(key);
        });

        document.querySelectorAll('[data-i18n-html]').forEach((el) => {
            const key = el.getAttribute('data-i18n-html');
            el.innerHTML = window.t(key);
        });

        document.querySelectorAll('[data-i18n-ph]').forEach((el) => {
            const key = el.getAttribute('data-i18n-ph');
            el.setAttribute('placeholder', window.t(key));
        });

        const btnId = document.getElementById('lang-btn-id');
        const btnEn = document.getElementById('lang-btn-en');
        if (btnId && btnEn) {
            if (lang === 'id') {
                btnId.className = "px-2 py-1 bg-marioGold text-black font-bold";
                btnEn.className = "px-2 py-1 bg-gray-800 text-gray-300 hover:text-white";
            } else {
                btnEn.className = "px-2 py-1 bg-marioGold text-black font-bold";
                btnId.className = "px-2 py-1 bg-gray-800 text-gray-300 hover:text-white";
            }
        }
    };

    window.setLang = function (lang) {
        localStorage.setItem('eldercat_lang', lang === 'en' ? 'en' : 'id');
        window.applyTranslations();
        if (typeof window.onLangChange === 'function') {
            window.onLangChange(window.getLang());
        }
    };

    window.addEventListener('DOMContentLoaded', window.applyTranslations);
})();
