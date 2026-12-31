/*
 * ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   devices.js — the This Computer page's rules, apart from its controls
 *
 *   ordered(report)      the devices `kdos hardware --json` printed, each
 *                        {label, name, detail, level}, those that need
 *                        attention first and otherwise in its order. A level
 *                        the page does not know is `skip`, never `ok`: a
 *                        device is said to work only when the command says so
 *   count(report, level) how many devices are at a level
 * ---------------------------------
 */

.pragma library

const LEVELS = ["ok", "note", "warn", "skip"];

function text(value) {
    return typeof value === "string" ? value : "";
}

function ordered(report) {
    if (!report || !Array.isArray(report.devices)) {
        return [];
    }
    const rows = report.devices
        .filter(d => d && text(d.label).length > 0)
        .map(d => ({
            label: d.label,
            name: text(d.name),
            detail: text(d.detail),
            level: LEVELS.indexOf(d.level) >= 0 ? d.level : "skip",
        }));
    return rows.filter(d => d.level === "warn").concat(rows.filter(d => d.level !== "warn"));
}

function count(report, level) {
    return ordered(report).filter(d => d.level === level).length;
}
