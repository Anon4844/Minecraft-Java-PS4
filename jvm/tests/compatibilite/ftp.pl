#!/usr/bin/perl
# Prépare un fichier de configuration curl pour le FTP de la console.  ftp.pl liste|envoi URL_BASE [RACINE_PC] < chemins
# liste : un dossier par ligne ; envoi : un fichier par ligne. « * » devant un ordre : son refus est ignoré.
use strict; my ($quoi, $base, $racine) = @ARGV;
sub u { my $s = shift; $s =~ s{([^A-Za-z0-9_.~/-])}{sprintf "%%%02X", ord $1}ge; $s }
sub q { my $s = shift; $s =~ s/(["\\])/\\$1/g; $s }
(my $loin = $base) =~ s{^ftp://[^/]*}{}; my ($n, %vu) = (0); binmode STDIN; binmode STDOUT;
while(my $l = <STDIN>) { chomp $l; print "next\n" if $n++; print "globoff\nsilent\nconnect-timeout = 8\nftp-method = nocwd\n";
  if($quoi eq "liste") { print "url = \"$base/", u($l), "/\"\nwrite-out = \"=== ", &q($l =~ s/%/%%/gr), "\\n\"\n"; next }
  my @d = split m{/}, $l; my $d = ""; pop @d;                   # les dossiers d'abord : sans CWD, curl ne les crée pas
  for(@d) { $d .= "/$_"; print "quote = \"*MKD ", &q("$loin$d"), "\"\n" unless $vu{$d}++ }
  print "quote = \"*DELE ", &q("$loin/$l"), "\"\nupload-file = \"", &q("$racine/$l"), "\"\nurl = \"$base/", u($l), "\"\n" }
