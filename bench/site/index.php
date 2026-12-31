<?php
/* The table of all Macs: takes what the program Benchmark sends, and shows it. One file for nearly any website with PHP (7.4 or newer), without a database; see README.md.
 *	GET	the table;  ?by=cpu|all|memory|2d|3d puts it in another order,  ?csv gives every number
 *	POST	one result, as plain text, just as ppc-bench writes it. The answer is a sentence for the person at the Mac
 * Beside it stand "tests" and "reference" (from bench/) and "models.txt" (from live/). Each result becomes a file in results/, named after its content: the same one sent twice
 * is there once, and to take one out of the table its file is deleted.
 * Nobody's name or address is kept with a result. So that one sender can't fill the table, a number made of the address and a secret that changes every day is remembered until
 * midnight (results/today.php, which no web server gives away, as it ends before it says anything). What comes in was written by somebody unknown: a line that doesn't look exactly as ppc-bench writes it refuses the whole.
 * GPL-2.0-or-later. */
declare(strict_types=1);
const EDITION = 1, BYTES = 4000, A_DAY = 12, INSIDE = 100, ALL_DAY = 400, AT_MOST = 20000;	/* the last four: results from one address, from one that belongs to a private network, from all, and in the table */
const GROUPS = ['cpu' => 'Processor', 'all' => 'All processors', 'memory' => 'Memory', '2d' => 'Windows', '3d' => '3D'];
const WORDS = ['mac' => '[A-Za-z]{3,12}\d{0,2},\d{1,2}', 'cpu' => '[A-Za-z0-9 .\/+()-]{2,40}', 'processors' => '[1-8]', 'mhz' => '\d{2,4}', 'ram' => '\d{2,5}', 'graphics' => '[0-9a-f]{4}:[0-9a-f]{4}|unknown',
	'renderer' => '[A-Za-z0-9 .\/:_()+,-]{2,90}', 'screen' => '\d{3,4}x\d{3,4}x\d{1,2}|none', 'system' => '[0-9][0-9a-z.~+-]{0,20}|unknown', 'kernel' => '[0-9][A-Za-z0-9._+-]{1,50}', 'emulator' => 'yes', 'slowed' => 'yes'];
final class Unusable extends Exception {}
const SHUT = "<?php exit; ?>\n";
$store = getenv('PPC_SCORES') ?: __DIR__ . '/results';

function lines(string $name): array { return array_values(array_filter(file(__DIR__ . '/' . $name, FILE_IGNORE_NEW_LINES) ?: [], fn($l) => trim($l) !== '' && $l[0] !== '#')); }
$tests = []; foreach (lines('tests') as $l) { $f = preg_split('/[\t|]/', $l); $tests[$f[0]] = ['group' => $f[1], 'title' => $f[2], 'unit' => $f[3], 'about' => $f[4]]; }
$base = []; foreach (lines('reference') as $l) { [$k, $v] = explode(' ', $l, 2); $base[$k] = $v; } $base_mac = $base['mac']; unset($base['mac']);
$models = []; foreach (lines('models.txt') as $l) { $f = explode('|', trim($l)); if (count($f) >= 3) $models[$f[0]] = $f[2] . (($f[3] ?? '') !== '' ? " ($f[3])" : ''); }

function middle(array $v): ?float { if (!$v) return null; sort($v); $n = count($v); return $n % 2 ? $v[intdiv($n, 2)] : ($v[$n / 2 - 1] + $v[$n / 2]) / 2; }
function mean(array $p): ?float { return $p ? exp(array_sum(array_map('log', $p)) / count($p)) : null; }	/* geometric, as add_up() in ppc-bench.c */
function parse(string $text): array
{
	global $tests, $base; $lines = explode("\n", rtrim(str_replace("\r", '', $text), "\n")); $last = array_pop($lines); $r = ['tests' => [], 'wrong' => [], 'groups' => []];
	if (!$lines || !preg_match('/\APPC-Mac-Linux benchmark (\d{1,3})\z/', $lines[0], $m)) throw new Unusable('That is no result of the program Benchmark.');
	if (!preg_match('/\Acheck ([0-9a-f]{8})\z/', $last, $c) || substr(hash('sha256', implode("\n", $lines) . "\n"), 0, 8) !== $c[1]) throw new Unusable('A line was changed or lost on the way. Please send it once more.');
	if ((int)$m[1] !== EDITION) throw new Unusable('This result is from another edition of the program. Please update the Mac and run the benchmark again.');
	foreach (array_slice($lines, 1) as $l) {
		[$k, $v] = array_pad(explode(' ', $l, 2), 2, ''); if (isset($r[$k]) || isset($r['tests'][$k])) throw new Unusable("The line \"$k\" is there twice.");
		if (isset(WORDS[$k])) { if (!preg_match('/\A(?:' . WORDS[$k] . ')\z/', $v)) throw new Unusable("The line \"$k\" isn't as the program writes it."); $r[$k] = $v; }
		elseif (isset($tests[$k])) { if (!preg_match('/\A(\d{1,7}\.\d{1,5})( wrong)?\z/', $v, $m) || (float)$m[1] <= 0 || (float)$m[1] > $base[$k] * 200) throw new Unusable("The number of \"$k\" can't be right."); $r['tests'][$k] = (float)$m[1]; if (isset($m[2])) $r['wrong'][] = $k; }
		else throw new Unusable("There is a line in it that the program doesn't write.");
	}
	foreach (WORDS as $k => $_) if (!isset($r[$k]) && $k !== 'emulator' && $k !== 'slowed') throw new Unusable("The line \"$k\" is missing.");
	if (isset($r['emulator'])) throw new Unusable('This is an emulated Mac. Its scores say more about the computer that emulates it.');
	if (isset($r['slowed'])) throw new Unusable('This Mac was slowed down. Please choose "Automatic" in Energy and Temperatures, and run the benchmark again.');
	foreach (GROUPS as $g => $_) { $p = []; foreach ($r['tests'] as $k => $v) if ($tests[$k]['group'] === $g && !in_array($k, $r['wrong'], true)) $p[] = 100 * $v / $base[$k]; if ($p) $r['groups'][$g] = mean($p); }
	if (!$r['groups']) throw new Unusable('There is nothing measured in it.'); $r['total'] = count($r['groups']) === count(GROUPS) ? mean(array_values($r['groups'])) : null; return $r;
}
function results(string $store): array { $all = []; foreach (glob("$store/*.txt") ?: [] as $f) { try { $all[] = parse((string)file_get_contents($f, false, null, 0, BYTES)) + ['day' => gmdate('Y-m', (int)filemtime($f))]; } catch (Unusable $e) { } } return $all; }
function mac(array $r): string { global $models; return $models[$r['mac']] ?? $r['mac']; }
function chip(array $r): string { return $r['renderer'] === 'none' ? 'no 3D' : trim((string)preg_replace(['/\s*\((?!R\)).*$/', '/^(Mesa DRI|Mesa|ATI|NVIDIA) /'], '', $r['renderer'])); }
function points(?float $v): string { return $v === null ? '–' : number_format($v, 0, '.', ''); }
function outside(string $a): bool { return (bool)filter_var($a, FILTER_VALIDATE_IP, FILTER_FLAG_NO_PRIV_RANGE | FILTER_FLAG_NO_RES_RANGE); }
function sender(): string	/* behind a proxy of one's own (a private address) it is the last one the proxy names. Nobody outside can pretend that */
{
	$a = (string)($_SERVER['REMOTE_ADDR'] ?? ''); if (outside($a)) return $a;
	$l = explode(',', (string)($_SERVER['HTTP_X_FORWARDED_FOR'] ?? '')); $b = trim((string)end($l)); return filter_var($b, FILTER_VALIDATE_IP) ? $b : $a;
}
function h(string $s): string { return htmlspecialchars($s, ENT_QUOTES | ENT_SUBSTITUTE, 'UTF-8'); }
function answer(int $code, string $text): void { http_response_code($code); header('Content-Type: text/plain; charset=utf-8'); echo $text, "\n"; exit; }

header('X-Content-Type-Options: nosniff'); header('Referrer-Policy: no-referrer');
if ($_SERVER['REQUEST_METHOD'] === 'POST') {
	$text = (string)file_get_contents('php://input', false, null, 0, BYTES + 1); if (strlen($text) > BYTES) answer(413, 'That is too long for a result.');
	try { $r = parse($text); } catch (Unusable $e) { answer(422, $e->getMessage()); }
	if (!is_dir($store)) @mkdir($store, 0750, true); $lock = @fopen("$store/today.php", 'c+'); if (!$lock || !flock($lock, LOCK_EX)) answer(500, "The website can't keep results at the moment. Please try again later.");
	$text = rtrim(str_replace("\r", '', $text), "\n") . "\n"; $file = "$store/" . substr(hash('sha256', $text), 0, 24) . '.txt'; $name = mac($r); $thanks = $r['total'] !== null ? "$name has " . points($r['total']) . ' points and is in the table now.' : "$name is in the table now. It has no total, because not every group could be measured.";
	if (is_file($file)) answer(200, "This result was sent before. $thanks");
	$day = gmdate('Y-m-d'); $t = json_decode(substr((string)stream_get_contents($lock), strlen(SHUT)), true); if (!is_array($t) || ($t['day'] ?? '') !== $day) $t = ['day' => $day, 'secret' => bin2hex(random_bytes(16)), 'from' => []];
	$who = sender(); $from = substr(hash_hmac('sha256', $who, $t['secret']), 0, 16);	/* some proxies don't know who asks: then everybody seems to come from inside */
	if (($t['from'][$from] ?? 0) >= (outside($who) ? A_DAY : INSIDE) || array_sum($t['from']) >= ALL_DAY || count(glob("$store/*.txt") ?: []) >= AT_MOST) answer(429, 'Enough results came in for today. Please send this one tomorrow.');
	if (file_put_contents("$file.new", $text) !== strlen($text) || !rename("$file.new", $file)) { @unlink("$file.new"); answer(500, "The website can't keep results at the moment. Please try again later."); }
	$t['from'][$from] = ($t['from'][$from] ?? 0) + 1; rewind($lock); ftruncate($lock, 0); fwrite($lock, SHUT . json_encode($t)); fclose($lock); answer(200, $thanks);
}
if (!in_array($_SERVER['REQUEST_METHOD'], ['GET', 'HEAD'], true)) { header('Allow: GET, HEAD, POST'); answer(405, 'Only the table can be read here, and results sent.'); }

$all = results($store);
if (isset($_GET['csv'])) {
	header('Content-Type: text/csv; charset=utf-8'); header('Content-Disposition: attachment; filename="ppc-mac-scores.csv"'); $o = fopen('php://output', 'w'); $info = array_diff(array_keys(WORDS), ['emulator', 'slowed']); $put = fn(array $l) => fputcsv($o, $l, ',', '"', '');
	$put(array_merge(['month', 'name'], $info, ['total'], array_map(fn($g) => "group $g", array_keys(GROUPS)), array_keys($tests), ['wrong']));
	foreach ($all as $r) $put(array_merge([$r['day'], mac($r)], array_map(fn($k) => $r[$k], $info), [$r['total'] === null ? '' : round($r['total'], 1)], array_map(fn($g) => isset($r['groups'][$g]) ? round($r['groups'][$g], 1) : '', array_keys(GROUPS)), array_map(fn($k) => $r['tests'][$k] ?? '', array_keys($tests)), [implode(' ', $r['wrong'])])); exit;
}
/* the same Mac with the same processor and graphics chip is one row, with the middle one of its scores */
$same = []; foreach ($all as $r) $same[implode('|', [$r['mac'], $r['cpu'], $r['processors'], round($r['mhz'] / 20), $r['graphics']])][] = $r;
$rows = []; foreach ($same as $rs) { $g = []; foreach (GROUPS as $k => $_) $g[$k] = middle(array_column(array_column($rs, 'groups'), $k)); $rows[] = ['total' => middle(array_filter(array_column($rs, 'total'), fn($v) => $v !== null)), 'groups' => $g, 'r' => $rs[0], 'n' => count($rs)]; }
$by = isset($_GET['by']) && is_string($_GET['by']) && isset(GROUPS[$_GET['by']]) ? $_GET['by'] : ''; $value = fn(array $x): ?float => $by === '' ? $x['total'] : $x['groups'][$by];
usort($rows, fn($a, $b) => ($value($b) ?? 0) <=> ($value($a) ?? 0) ?: ($b['groups']['cpu'] ?? 0) <=> ($a['groups']['cpu'] ?? 0)); $most = max(125, 1.04 * max(array_merge([0], array_map(fn($x) => $value($x) ?? 0, $rows))));
header('Content-Type: text/html; charset=utf-8'); header("Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; img-src data:; base-uri 'none'; form-action 'none'"); header('Cache-Control: max-age=60');
?>
<!DOCTYPE html>
<html lang="en">
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><meta name="color-scheme" content="light dark">
<title>How fast are the PowerPC Macs?</title><meta name="description" content="Benchmark scores of G4 and G5 Macs running Linux, sent by the people who own them.">
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 16 16'%3E%3Cpath d='M2 14V9h3v5zm4.500 0V5h3v9zM11 14V2h3v12z' fill='%231f8be6'/%3E%3C/svg%3E">
<style>
:root { --back: #f4f5f7; --card: #fff; --ink: #16181d; --soft: #5b616d; --line: #dfe2e8; --bar: #1877cf; --rail: #e9ecf1; }
@media (prefers-color-scheme: dark) { :root { --back: #101218; --card: #191c24; --ink: #eceef2; --soft: #a2a9b7; --line: #2a2f3a; --bar: #3a93ea; --rail: #262b36; } }
* { box-sizing: border-box; } body { margin: 0; background: var(--back); color: var(--ink); font: 16px/1.5 system-ui, "Open Sans", sans-serif; }
header { background: radial-gradient(120% 140% at 0 100%, #0f3b35 0, transparent 55%), radial-gradient(120% 140% at 100% 100%, #2c2358 0, transparent 55%), #12151c; color: #f2f4f8; border-bottom: 4px solid; border-image: linear-gradient(90deg, #20bfa2, #1f8be6, #7a5af0) 1; }
header div, main { max-width: 1040px; margin: 0 auto; padding: 0 20px; } header div { padding-top: 44px; padding-bottom: 36px; }
h1 { margin: 0 0 10px; font-size: clamp(1.7rem, 5vw, 2.5rem); line-height: 1.15; font-weight: 700; text-wrap: balance; } header p { margin: 0; max-width: 62ch; color: #c4cad6; }
nav { display: flex; flex-wrap: wrap; gap: 8px; margin: 26px 0 14px; align-items: center; } nav span { color: var(--soft); margin-right: 4px; }
nav a { color: var(--ink); text-decoration: none; padding: 5px 13px; border: 1px solid var(--line); border-radius: 99px; background: var(--card); } nav a:hover { border-color: var(--bar); } nav a[aria-current] { background: var(--ink); color: var(--back); border-color: var(--ink); }
a { color: var(--bar); } a:focus-visible { outline: 2px solid var(--bar); outline-offset: 2px; }
.wrap { overflow-x: auto; background: var(--card); border: 1px solid var(--line); border-radius: 12px; } table { border-collapse: collapse; width: 100%; } th, td { padding: 12px 10px; text-align: right; font-variant-numeric: tabular-nums; vertical-align: middle; } tbody tr { border-top: 1px solid var(--line); }
thead th { font-weight: 500; font-size: .84rem; color: var(--soft); line-height: 1.25; vertical-align: bottom; } th:first-child, td:first-child { padding-left: 18px; } th:last-child, td:last-child { padding-right: 18px; }
tbody th { text-align: left; font-weight: 600; min-width: 215px; } tbody th small { display: block; font-weight: 400; color: var(--soft); font-size: .84rem; } thead th:first-child, thead .score { text-align: left; }
.score { width: 34%; min-width: 190px; } td.score > div { display: flex; align-items: center; gap: 12px; } td.score b { min-width: 2.6em; text-align: right; font-size: 1.12rem; }
.rail { position: relative; flex: 1; height: 12px; border-radius: 0 4px 4px 0; background: var(--rail); } .rail i { display: block; height: 100%; min-width: 2px; border-radius: 0 4px 4px 0; background: var(--bar); } .rail::after { content: ""; position: absolute; left: var(--hundred); top: -4px; bottom: -4px; width: 1.5px; background: var(--ink); opacity: .55; }
.chosen { font-weight: 600; } .notes { color: var(--soft); max-width: 72ch; padding: 8px 0 48px; } .notes h2 { color: var(--ink); font-size: 1.1rem; margin: 26px 0 4px; } .notes p { margin: 0 0 8px; } .none { padding: 44px 20px; text-align: center; }
@media (max-width: 760px) { .rest { display: none; } .score { min-width: 130px; } tbody th { min-width: 0; } }
</style>
<header><div><h1>How fast are the PowerPC Macs?</h1><p>Sent by the people who own them, with the program Benchmark of PPC-Mac-Linux. 100 is about what <?= h($base_mac) ?> reaches; 200 is twice as fast.</p></div></header>
<main>
<?php if ($rows): ?>
<nav aria-label="Order"><span>Order by</span><?php foreach (['' => 'Total'] + GROUPS as $k => $n) echo '<a href="?', $k === '' ? '' : 'by=' . $k, '"', (string)$k === $by ? ' aria-current="true"' : '', '>', h($n), '</a>'; ?></nav>
<div class="wrap" style="--hundred: <?= round(10000 / $most, 2) ?>%"><table>
<thead><tr><th scope="col">Mac</th><th scope="col" class="score"><?= h($by === '' ? 'Total' : GROUPS[$by]) ?> (the line is 100)</th><?php foreach (GROUPS as $k => $n) echo '<th scope="col" class="rest">', h($n), '</th>'; ?><th scope="col" class="rest">Sent</th></tr></thead>
<tbody>
<?php foreach ($rows as $x): $r = $x['r']; $v = $value($x); ?>
<tr><th scope="row"><?= h(mac($r)) ?><small><?= $r['processors'] > 1 ? $r['processors'] . ' × ' : '', h($r['cpu']), ', ', h($r['mhz']), ' MHz · ', h(chip($r)) ?></small></th><td class="score"><div><b><?= points($v) ?></b><span class="rail"><?php if ($v !== null) echo '<i style="width: ', round(100 * $v / $most, 2), '%"></i>'; ?></span></div></td><?php foreach ($x['groups'] as $k => $g) echo '<td class="rest', (string)$k === $by ? ' chosen' : '', '">', points($g), '</td>'; ?><td class="rest"><?= $x['n'] ?></td></tr>
<?php endforeach ?>
</tbody></table></div>
<?php else: ?>
<div class="wrap none" style="margin-top: 28px">Nobody has sent a score yet. Yours can be the first.</div>
<?php endif ?>
<div class="notes">
<h2>Add your Mac</h2><p>Open Benchmark in the menu of PPC-Mac-Linux, start it, and choose “Send Scores…”. It needs no account.</p>
<h2>What the numbers mean</h2><p>Each group has several tests, and its score is their geometric mean; the total is that of the five groups. A Mac that can't do one of them, such as 3D without a driver, has no total. If the same kind of Mac was sent more than once, the middle one of its scores is shown.<?php if ($rows) echo ' <a href="?csv">Every single number as a file</a>'; ?></p>
<p>The numbers are as they were sent. Nothing can keep people from changing them first, so take a single surprising score with care.</p>
<h2>What is kept</h2><p>The model of the Mac, its processor, memory, graphics chip, screen size and versions, and the numbers. No name, no address, no cookies.</p>
</div>
</main>
</html>
