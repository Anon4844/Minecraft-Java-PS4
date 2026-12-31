#!/usr/bin/env perl
# rassembler.pl issues.json VERSION_LANCEUR [nos_mesures.tsv] > compat.json
# Règles : tests/compatibilite/NIVEAUX.md. Le contenu des formulaires est écrit par des inconnus : on n'en
# reprend que des morceaux passés au crible, jamais de texte libre, et rien n'est évalué ni exécuté.
use strict; use warnings;
use JSON::PP;
use Time::Local qw(timegm);
use Encode qw(encode_utf8);
my ($fichier, $courante, $mesures) = @ARGV;
die "usage\n" unless defined $courante && $courante =~ /\A[0-9]{2}\.[0-9]{2}\z/;
my $maintenant = ($ENV{MAINTENANT} // '') =~ /\A([0-9]+)\z/ ? $1 : time;
my $ID = qr/[A-Za-z0-9]{8}/;
my $MC = qr/[0-9]{1,2}(?:\.[0-9]{1,2}){1,2}/;
my $CH = qr/(?:forge|neoforge|fabric|quilt|legacy-fabric)?/;
my $MAXI_ENTREES = 1500;        # compat.json reste sous les 512 Ko que lit le launcher

sub jour { my @t = gmtime($_[0]); sprintf "%04d-%02d-%02d", $t[5] + 1900, $t[4] + 1, $t[3] }
sub secondes {
    my ($a, $m, $j) = ($_[0] // '') =~ /\A(20[0-9]{2})-([0-9]{2})-([0-9]{2})/ or return undef;
    return eval { timegm(0, 0, 12, $j, $m - 1, $a) };
}

# La ligne du launcher, entière ou rien.
sub ligne {
    my ($s) = @_;
    return undef if length($s) > 500;
    my @m = $s =~ /\Av=([12])~l=([0-9]{2}\.[0-9]{2})~mc=($MC)~ch=($CH)~c=(ps4|pro|emu)~ips=([0-9]{1,3})~min=([0-9]{1,3})~pl=([0-8])~av=([0-5])~reg=([01])~hors=([01])~modif=([01])(?:~mot=([0-3])~plg=(-1|[0-9]{1,2})~gs=([01])(?:~ete=([1-9][0-9]?))?)?(?:~pack=($ID)\.($ID))?(?:~sh=($ID)\.($ID))?(?:~mods=($ID\.$ID(?:_$ID\.$ID){0,39}))?(?:~plus=([1-9][0-9]{0,2}))?\z/a
        or return undef;
    my $v = shift @m;
    my ($mot, $plg, $gs, $ete) = splice @m, 11, 4;
    return undef if ($v == 2) != defined $mot;    # v=2 les dit tous les trois, v=1 aucun
    my %r = (l => $m[0], mc => $m[1], ch => $m[2], emu => $m[3] eq 'emu', ips => $m[4] + 0, min => $m[5] + 0, pl => $m[6] + 0, av => $m[7] + 0, reg => $m[8] + 0, hors => $m[9] + 0, modif => $m[10] + 0, plus => $m[16] // 0,
             mot => $mot // 0, plg => $plg // -1, gs => $gs // 0, ete => $ete // 0);
    my ($pp, $pv, $sp, $sv, $mods) = @m[11 .. 15];
    $r{pack} = [$pp, $pv] if defined $pp;
    $r{sh} = [$sp, $sv] if defined $sp;
    my %vu;
    $r{mods} = [ grep { !$vu{$_->[0]}++ } map { [split /\./] } split /_/, $mods // '' ];
    return undef if $r{ips} > 240 || ($r{l} cmp $courante) > 0;
    return \%r;
}

# La liste déroulante du formulaire : ses valeurs exactes, ou rien. Le texte libre (autre moteur, remarque) n'est pas lu.
my %MOTEUR = ('Atelier' => 1, 'Mesa' => 2, 'Autre, à préciser / Other, please specify' => 3);
sub moteur_choisi {
    my ($corps) = @_;
    $corps =~ s/^### Remarque .*//ms;          # un titre recopié dans la remarque ne compte pas
    my ($choix) = $corps =~ m{^### Moteur graphique / Graphics engine[ \t\r]*\n\s*([^\r\n]+?)[ \t]*\r?$}m or return undef;
    return $MOTEUR{encode_utf8($choix)};
}

# Niveau d'un seul rapport, de 1 (Cassé) à 5 (Platine) ; 0 : pas de quoi juger.
sub niveau {
    my ($r) = @_;
    my ($ips, $min, $pl, $av) = @$r{qw(ips min pl av)};
    if ($min < 2) { return $pl || $av == 1 ? 1 : 0 }
    my $n = !$ips ? 0 : $ips >= 40 ? 5 : $ips >= 30 ? 4 : $ips >= 20 ? 3 : $ips >= 10 ? 2 : 1;
    return 0 if !$n && !$av;
    $n ||= $av;
    $n = 4 if $n > 4 && ($min < 10 || $r->{reg});
    $n = 2 if $n > 2 && $pl;
    if ($av && $av < $n) { $n = $av }
    elsif ($av > $n && !$pl) { $n++; $n = 4 if $n > 4 && ($min < 10 || $r->{reg}) }
    $n = 3 if $n > 3 && $r->{ete};        # des mods éteints sur PS4 : jouable, mais incomplet
    return $n;
}

# Ce que le rapport dit de chaque chose : un échec n'accuse que ce qu'on peut désigner.
sub sujets {
    my ($r, $n) = @_;
    my $mods = @{ $r->{mods} };
    my $autres = $r->{hors} || $r->{plus};
    my @s;
    my $seul = !$r->{pack} && !$autres;
    push @s, ['version', '', ''] if $seul && !$r->{sh} && !$mods;
    push @s, ['modpack', @{ $r->{pack} }] if $r->{pack} && !$r->{modif} && !$r->{hors} && (!$r->{sh} || $n >= 3);
    push @s, ['shader', @{ $r->{sh} }] if $r->{sh} && ($n >= 3 || $r->{pl} == 7 || ($seul && !$mods));    # pl 7 : CAUSE_SHADER
    if ($n >= 3 || ($mods <= 3 && $seul)) { push @s, map { ['mod', @$_] } @{ $r->{mods} } }
    return @s;
}

# ---- les formulaires ----
open my $f, '<:raw', $fichier or die "issues : $!\n";
my $texte = do { local $/; <$f> };
my $js = JSON::PP->new->utf8->max_depth(40);
my @issues;
# gh --paginate met les pages bout à bout
$js->incr_parse($texte);
while (defined(my $page = $js->incr_parse)) { push @issues, ref $page eq 'ARRAY' ? @$page : () }

my (%voix, %par_compte);
for my $i (sort { ($b->{number} // 0) <=> ($a->{number} // 0) } grep { ref $_ eq 'HASH' } @issues) {
    next if $i->{pull_request} || ($i->{state_reason} // '') eq 'not_planned';
    next if grep { ref $_ eq 'HASH' && ($_->{name} // '') eq 'rejete' } @{ $i->{labels} || [] };
    next unless ($i->{title} // '') =~ /\A\[compat\]/;
    my $compte = ref $i->{user} eq 'HASH' ? $i->{user}{id} // '' : '';
    next unless $compte =~ /\A[0-9]+\z/a;
    my $quand = secondes($i->{created_at}) // next;
    my ($brut) = ($i->{body} // '') =~ /^### Rapport[ \t\r]*\n\s*([^\r\n]+?)[ \t]*\r?$/m or next;
    my $r = ligne($brut) // next;
    $r->{mot} = moteur_choisi($i->{body}) // $r->{mot} if $r->{mot} != 3;
    # autre moteur ou greffons : ce n'est pas ce que verra un joueur ordinaire
    next if $r->{mot} == 3 || $r->{plg} > 0 || $r->{gs};
    next if ++$par_compte{$compte} > 50;         # au plus 50 rapports comptés par compte
    my $n = niveau($r) or next;
    my $age = ($maintenant - $quand) / 86400;
    next if $age > 365 || $age < -2;
    for my $s (sujets($r, $n)) {
        my $cle = join "\t", @$s, $r->{mc}, $r->{ch}, $r->{emu} ? 'emulateur' : 'communaute';
        # une voix par compte, par sujet et par version du launcher : la plus récente
        $voix{$cle}{"$compte $r->{l}"} //= { n => $n, l => $r->{l}, age => $age, quand => $quand, ips => $r->{ips}, compte => $compte, mot => $r->{mot} };
    }
}

my @sortie;
for my $cle (sort keys %voix) {
    my @v = values %{ $voix{$cle} };
    my @neuves = grep { $_->{l} eq $courante } @v;
    my %comptes = map { $_->{compte} => 1 } @neuves;
    @v = @neuves if keys %comptes >= 3;          # assez d'avis sur la version actuelle : les anciens ne comptent plus
    my $total = 0;
    for (@v) { $_->{poids} = ($_->{l} eq $courante ? 4 : 1) * ($_->{age} < 90 ? 2 : 1); $total += $_->{poids} }
    my ($cumul, $niv) = (0);
    for (sort { $a->{n} <=> $b->{n} } @v) { $cumul += $_->{poids}; if ($cumul * 2 >= $total) { $niv = $_->{n}; last } }    # médiane, le plus bas à égalité
    my @ips = sort { $a <=> $b } grep { $_ } map { $_->{ips} } @v;
    my %c = map { $_->{compte} => 1 } @v;
    my ($dernier) = sort { $b->{quand} <=> $a->{quand} } @v;
    my ($lanceur) = sort { $b cmp $a } map { $_->{l} } @v;
    my ($t, $id, $version, $mc, $ch, $src) = split /\t/, $cle, -1;
    my %m = map { $_->{mot} => 1 } @v;
    my $mot = keys %m == 1 ? (undef, 'atelier', 'mesa')[(keys %m)[0]] : undef;
    push @sortie, { ($mot ? (mot => $mot) : ()), t => $t, id => $id, v => $version, mc => $mc, ch => $ch, src => $src, niv => $niv + 0, n => scalar keys %c,
                    ips => @ips ? $ips[int(@ips / 2)] + 0 : 0, l => $lanceur, d => jour($dernier->{quand}), old => $lanceur eq $courante ? 0 : 1 };
}
@sortie = (sort { $b->{n} <=> $a->{n} || $b->{d} cmp $a->{d} || "$a->{t} $a->{id} $a->{mc}" cmp "$b->{t} $b->{id} $b->{mc}" } @sortie);

# ---- nos mesures : sorte, id, version, mc, chargeur, source, niveau, ips, date, lanceur ----
my @nous;
if (defined $mesures && open my $m, '<', $mesures) {
    while (my $l = <$m>) {
        chomp $l; next if $l =~ /\A(?:#|\s*\z)/;
        my ($t, $id, $v, $mc, $ch, $src, $niv, $ips, $d, $lan) = split /\t/, $l, -1;
        my $bon = defined $lan && $t =~ /\A(?:version|modpack|mod|shader)\z/ && $mc =~ /\A$MC\z/ && $ch =~ /\A$CH\z/
            && $src =~ /\A(?:console|emulateur)\z/ && $niv =~ /\A[1-5]\z/ && $ips =~ /\A[0-9]{1,3}\z/ && $d =~ /\A20[0-9]{2}-[0-9]{2}-[0-9]{2}\z/
            && $lan =~ /\A[0-9]{2}\.[0-9]{2}\z/ && ($t eq 'version' ? $id eq '' && $v eq '' : $id =~ /\A$ID\z/ && $v =~ /\A$ID\z/);
        die "nos_mesures, ligne $. refusée\n" unless $bon;
        push @nous, { t => $t, id => $id, v => $v, mc => $mc, ch => $ch, src => $src, niv => $niv + 0, n => 1,
                      ips => $ips + 0, l => $lan, d => $d, old => $lan eq $courante ? 0 : 1 };
    }
}
@sortie = (@nous, @sortie);
splice @sortie, $MAXI_ENTREES if @sortie > $MAXI_ENTREES;
my $out = JSON::PP->new->canonical->ascii;
print '{"format":1,"maj":', $out->allow_nonref->encode(jour($maintenant)), ',"launcher":"', $courante, '","e":[', "\n",
      join(",\n", map { $out->encode($_) } @sortie), "\n]}\n";
