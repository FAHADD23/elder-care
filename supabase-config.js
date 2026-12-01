// Konfigurasi Supabase ElderCat (Project URL & Public Anon Key)
window.ELDERCAT_SUPABASE_URL = "https://amroatabjplqigpmiyzu.supabase.co";
window.ELDERCAT_SUPABASE_KEY = "sb_publishable_d-Y2aLit5ci8N7ufJZ4TxQ_WQG4ip1v";

window.sb = window.supabase.createClient(
    window.ELDERCAT_SUPABASE_URL,
    window.ELDERCAT_SUPABASE_KEY
);
