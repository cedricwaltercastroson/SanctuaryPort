//! Console-only adapter for the existing SanctuaryPort package installer.
use sanctuaryport_launcher::core::pkg_install;
use std::path::Path;

fn run() -> Result<(), Box<dyn std::error::Error>> {
    let args: Vec<_> = std::env::args_os().skip(1).collect();
    match args.as_slice() {
        [mode, source] if mode == "inspect" => {
            let info = pkg_install::read_info(Path::new(source))?;
            let kind = if info.is_patch() && info.is_game() { "update" }
                else if info.is_game() { "base" }
                else if info.category == "ac" || matches!(info.content_type, 0x1b | 0x1e | 0x1f) { "dlc" }
                else { return Err("unsupported package type".into()); };
            println!("{kind}\t{}\t{}\t{}", info.title_id, info.label, info.content_id);
        }
        [mode, source, destination] if mode == "install" => {
            let target = Path::new(destination);
            if target.exists() { return Err("install target already exists".into()); }
            let mut last = u64::MAX;
            let mut progress = |done: u64, total: u64, file: &str| {
                let percent = done.saturating_mul(100).checked_div(total).unwrap_or(100);
                if last != percent { eprintln!("{percent:3}% {file}"); last = percent; }
                true
            };
            let bytes = pkg_install::install(Path::new(source), target, &mut progress)?;
            eprintln!("Imported {bytes} bytes");
        }
        _ => return Err("usage: sanctuary-native-pkg inspect PKG | install PKG NEW_DIR".into()),
    }
    Ok(())
}

fn main() {
    // Do not inherit the upstream development-only partial extraction filter.
    std::env::remove_var("SP_PKG_ONLY");
    if let Err(error) = run() { eprintln!("Native package importer: {error}"); std::process::exit(1); }
}
