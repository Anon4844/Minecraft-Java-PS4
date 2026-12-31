#!/usr/bin/env perl
# Faux formulaires, honnêtes et malveillants, passés à rassembler.pl.  agregation.pl rassembler.pl dossier lignes.txt
use strict; use warnings;
use utf8;
binmode STDOUT, ":utf8"; binmode STDERR, ":utf8";
use JSON::PP;
my ($script, $dir, $lignes) = @ARGV;
my $maintenant = 1798113600;       # 24/12/2026
my ($n, $num) = (0, 0);
sub ok { my ($v, $quoi) = @_; $n++; die "ECHEC : $quoi\n" unless $v }
sub ligne {
    my %a = (l => '01.00', mc => '1.20.1', ch => 'fabric', ips => 45, min => 30, pl => 0, av => 0, reg => 0, hors => 0, modif => 0, fin => '', @_);
    return "v=1~l=$a{l}~mc=$a{mc}~ch=$a{ch}~c=ps4~ips=$a{ips}~min=$a{min}~pl=$a{pl}~av=$a{av}~reg=$a{reg}~hors=$a{hors}~modif=$a{modif}$a{fin}";
}
sub issue {
    my ($compte, $l, %a) = @_;
    return { number => ++$num, title => '[compat]', state => 'open', user => { id => $compte, login => "joueur$compte" }, labels => [],
             created_at => '2026-12-20T10:00:00Z', body => "### Rapport\n\n$l\n\n### Remarque / Comment\n\n_No response_\n", %a };
}
sub rassembler {
    my ($issues, $tsv, $version) = @_;
    open my $f, '>', "$dir/issues.json" or die; print $f JSON::PP->new->utf8->encode($issues); close $f;
    my @cmd = ('perl', $script, "$dir/issues.json", $version // '01.00', $tsv // "$dir/absent.tsv");
    local $ENV{MAINTENANT} = $maintenant;
    open my $s, '-|', @cmd or die; my $t = do { local $/; <$s> }; close $s or die "rassembler a échoué\n";
    open my $o, '>', "$dir/compat.json" or die; print $o $t; close $o;
    return (decode_json($t), $t);
}
my $P = '~pack=1KVo5zza.abcdEFGH';
sub cherche { my ($j, $t, $id) = @_; grep { $_->{t} eq $t && $_->{id} eq ($id // '') } @{ $j->{e} } }

# niveaux
for my $c ([{}, 5], [{ ips => 30 }, 4], [{ ips => 25 }, 3], [{ ips => 15 }, 2], [{ ips => 5 }, 1], [{ min => 5 }, 4], [{ reg => 1 }, 4], [{ pl => 8 }, 2],
           [{ min => 0, pl => 8, ips => 0 }, 1], [{ av => 2 }, 2], [{ ips => 30, av => 5 }, 5], [{ ips => 25, av => 5 }, 4], [{ reg => 1, av => 5 }, 4], [{ pl => 1, av => 5 }, 2], [{ ips => 0, av => 3 }, 3]) {
    my ($j) = rassembler([issue(1, ligne(%{ $c->[0] }))]);
    my ($e) = cherche($j, 'version');
    ok($e && $e->{niv} == $c->[1], "niveau " . join(' ', %{ $c->[0] }) . " => $c->[1], obtenu " . ($e ? $e->{niv} : 'rien'));
}
ok(!@{ (rassembler([issue(1, ligne(min => 1))]))[0]{e} }, 'partie trop courte ignorée');

# confiance, médiane, voix unique, anciennes versions
my ($j) = rassembler([ map({ issue($_, ligne(fin => $P)) } 1 .. 3), issue(4, ligne(fin => $P, ips => 5)), map({ issue(1, ligne(fin => $P, ips => 5)) } 1 .. 0) ]);
my ($e) = cherche($j, 'modpack', '1KVo5zza'); ok($e->{n} == 4 && $e->{niv} == 5, 'médiane de 4 joueurs');
ok(!cherche($j, 'version'), 'un modpack ne note pas la version seule');
($j) = rassembler([ issue(2, ligne(fin => $P)), map { issue(1, ligne(fin => $P, ips => 5)) } 1 .. 40 ]);
($e) = cherche($j, 'modpack', '1KVo5zza'); ok($e->{n} == 2, 'un compte, une voix');
($j) = rassembler([ map({ issue($_, ligne(fin => $P, l => '00.90', ips => 5)) } 1 .. 9), map { issue($_, ligne(fin => $P)) } 10 .. 12 ]);
($e) = cherche($j, 'modpack', '1KVo5zza'); ok($e->{niv} == 5 && $e->{n} == 3 && !$e->{old}, 'les anciennes versions s\'effacent');
($j) = rassembler([ issue(1, ligne(fin => $P, l => '00.90')) ]); ($e) = cherche($j, 'modpack', '1KVo5zza'); ok($e->{old} == 1, 'marqué ancien');
ok(!@{ (rassembler([ issue(1, ligne(), created_at => '2025-01-01T00:00:00Z') ]))[0]{e} }, 'trop vieux');

# attribution
my $M = '~mods=AAAAAAAA.11111111_BBBBBBBB.22222222';
($j) = rassembler([ issue(1, ligne(fin => $M, pl => 8, min => 1)) ]); ok(cherche($j, 'mod', 'AAAAAAAA'), '2 mods : échec attribué');
($j) = rassembler([ issue(1, ligne(fin => "$M~plus=5", pl => 8, min => 1)) ]); ok(!@{ $j->{e} }, 'liste tronquée : pas d\'accusation');
($j) = rassembler([ issue(1, ligne(fin => $P, modif => 1)) ]); ok(!cherche($j, 'modpack', '1KVo5zza'), 'modpack modifié');

# malveillants
my $bon = ligne();
my @mechants = (
    issue(1, "\$(rm -rf /)"), issue(2, "`id`"), issue(3, "$bon; echo x"), issue(4, "$bon\"}],\"e\":[{"), issue(5, ligne(mc => '1.20.1$(id)')),
    issue(6, ligne(fin => '~mods=../../../x.11111111')), issue(7, ligne(ips => 999)), issue(8, ligne(l => '99.99')), issue(9, ligne(mc => '198.51.100.2')),
    issue(10, ligne(fin => '~mods=' . join('_', ('AAAAAAAA.11111111') x 100))), issue(11, "x" x 100000), issue(12, ligne(ch => '<script>')),
    issue(13, $bon, title => 'bogue'), issue(14, $bon, pull_request => {}), issue(15, $bon, state_reason => 'not_planned'),
    issue(16, $bon, labels => [{ name => 'rejete' }]), issue(17, $bon, body => undef), issue(18, $bon, user => undef), issue(19, $bon, created_at => 'hier'),
    issue("20; x", $bon), issue(21, "\x{0660}" . $bon), 'pas un objet', 42, undef,
);
($j, my $t) = rassembler(\@mechants);
ok(!@{ $j->{e} }, 'aucun rapport malveillant retenu : ' . $t);
($j, $t) = rassembler([ @mechants, issue(30, $bon) ]); ok(@{ $j->{e} } == 1 && $t !~ /script|rm -rf|joueur/, 'le bon passe seul, sans nom de compte');
($j, $t) = rassembler([ issue(1, $bon, body => "### Rapport\n\n$bon\n\n### Remarque / Comment\n\nSECRET Steve 10.0.0.1\n") ]);
ok($t !~ /SECRET|Steve|10\.0/, 'la remarque n\'est pas reprise');

# l'émulateur : testé, avec son niveau, compté à part ; une ligne fausse arrête tout
open my $f, '>', "$dir/nous.tsv" or die;
print $f "# c\nmodpack\t1KVo5zza\tabcdEFGH\t1.21.1\tfabric\temulateur\t4\t60\t2026-12-24\t01.00\n"; close $f;
($j) = rassembler([], "$dir/nous.tsv"); ok($j->{e}[0]{src} eq 'emulateur' && $j->{e}[0]{niv} == 4, 'émulateur avec son niveau');
(my $emu = ligne(fin => $P)) =~ s/~c=ps4~/~c=emu~/;
($j) = rassembler([ issue(1, $emu), issue(2, ligne(fin => $P, ips => 15)) ]);
my %src = map { $_->{src} => $_->{niv} } cherche($j, 'modpack', '1KVo5zza'); ok($src{emulateur} == 5 && $src{communaute} == 2, 'émulateur jamais mêlé à la PS4');

# moteur graphique et greffons (v=2) ; v=1 reste lue
sub v2 {
    my %a = (mot => 1, plg => 0, gs => 0, @_);
    my ($mot, $plg, $gs) = delete @a{qw(mot plg gs)};
    my $l = ligne(%a, fin => "~mot=$mot~plg=$plg~gs=$gs$P"); $l =~ s/\Av=1/v=2/; return $l;
}
sub pack_de { my ($r) = @_; my ($e) = cherche($r, 'modpack', '1KVo5zza'); return $e }
sub corps {
    my ($l, $choix, $autre, $remarque) = @_;
    return (body => "### Rapport\n\n$l\n\n### Moteur graphique / Graphics engine\n\n$choix\n\n### Autre moteur ou plugins / Other engine or plugins\n\n"
                    . ($autre // '_No response_') . "\n\n### Remarque / Comment\n\n" . ($remarque // '_No response_') . "\n");
}
sub seul { my ($r) = rassembler([ issue(1, @_) ]); return pack_de($r) }
my ($AT, $ME, $AU, $RAP) = ('Atelier', 'Mesa', 'Autre, à préciser / Other, please specify', 'Celui du rapport / As in the report');
ok(seul(v2())->{mot} eq 'atelier' && seul(v2(mot => 2))->{mot} eq 'mesa', 'moteur indiqué');
ok(!exists seul(v2(mot => 0))->{mot} && !exists seul(ligne(fin => $P))->{mot} && seul(ligne(fin => $P))->{niv} == 5, 'inconnu et v=1 : sans mot');
ok(seul(v2(plg => -1))->{niv} == 5, 'greffons inconnus : compté');
(my $ete = v2()) =~ s/~gs=0/~gs=0~ete=2/; ok(seul($ete)->{niv} == 3, 'mods éteints : Argent au plus'); (my $ete0 = v2()) =~ s/~gs=0/~gs=0~ete=0/; ok(!seul($ete0), 'ete=0 refusé');
ok(!seul(v2(mot => 3)) && !seul(v2(plg => 2)) && !seul(v2(gs => 1)) && !seul(v2(plg => -1, gs => 1)), 'autre moteur ou greffons : pas compté');
my ($jm) = rassembler([ issue(1, v2()), issue(2, v2(mot => 2)), issue(3, v2(plg => 1, ips => 5)), issue(4, v2(mot => 3, ips => 5)) ]);
ok(pack_de($jm)->{n} == 2 && pack_de($jm)->{niv} == 5 && !exists pack_de($jm)->{mot}, 'Atelier et Mesa ensemble, mélangés');
($jm) = rassembler([ issue(1, v2(plg => 1)), issue(1, v2(ips => 15)) ]);
ok(pack_de($jm)->{niv} == 2, 'une partie écartée ne prend pas la voix');
ok(seul(v2(), corps(v2(), $ME))->{mot} eq 'mesa', 'la liste corrige');
ok(seul(v2(), corps(v2(), $RAP))->{mot} eq 'atelier' && seul(v2(), corps(v2(), '_No response_'))->{mot} eq 'atelier' && seul(v2(), corps(v2(), 'None'))->{mot} eq 'atelier', 'celui du rapport');
ok(!seul(v2(), corps(v2(), $AU)) && !seul(v2(mot => 3), corps(v2(mot => 3), $AT)), 'autre : écarté');
for my $faux ('mesa', 'Mesa; rm -rf /', 'Mesa "}]}', 'Autre', 'x' x 100000, '$(id)', "\x{202e}aseM") {
    ok(seul(v2(), corps(v2(), $faux))->{mot} eq 'atelier', 'liste falsifiée ignorée');
}
my ($hostile, $texte) = rassembler([ issue(1, v2(), corps(v2(), $RAP, 'SECRET"},{"mot":"mesa', "### Moteur graphique / Graphics engine\n\n$AU\nSECRET <script>")) ]);
ok(pack_de($hostile)->{mot} eq 'atelier' && $texte !~ /SECRET|script/, 'texte libre jamais repris');
ok(seul(v2(), body => "### Rapport\n\n" . v2() . "\n\n### Remarque / Comment\n\n### Moteur graphique / Graphics engine\n\n$AU\n"), 'faux titre dans la remarque');
(my $sans = v2()) =~ s/~gs=0//; (my $v1 = v2()) =~ s/\Av=2/v=1/; (my $v2 = ligne(fin => $P)) =~ s/\Av=1/v=2/;
(my $v3 = v2()) =~ s/\Av=2/v=3/;
for my $l ($sans, $v1, $v2, $v3, v2(mot => 4), v2(plg => 100), v2(plg => -2), v2(gs => 2), v2(mot => 'Mesa'), v2(plg => 'hook.prx')) {
    ok(!seul($l), "ligne refusée : $l");
}

# ce que compose le launcher est accepté, et le résultat est relu par essai.c ensuite
open $f, '<', $lignes or die; my @l = <$f>; chomp @l;
my ($courante) = $l[0] =~ /~l=([0-9.]+)~/;
($j) = rassembler([ map { issue(100 + $_, $l[$_]) } 0 .. $#l ], undef, $courante);
ok(scalar(() = cherche($j, 'mod', 'PROJ0000')), 'ligne du launcher acceptée');
print "OK : $n vérifications d'agrégation\n";
