#!/usr/bin/env perl
# Verify and fuzz coverage: which tested functions (tests/test_<func>.c) are
# called in a tests/verify/*.c model checker test, and which have a
# tests/fuzz/fuzz_<func>.c harness calling them.
# Usage: perl tests/verify/coverage.pl [-v] [--min=PCT] [srcdir]
#   -v: list the unverified and unfuzzed functions,
#   --min=PCT: exit 1 when the verify coverage is below PCT percent.
use strict;
use warnings;

my $verbose = grep { $_ eq '-v' } @ARGV;
my ($min) = map { /^--min=(\d+(?:\.\d+)?)$/ ? $1 : () } @ARGV;
my ($top) = grep { !/^-/ } @ARGV;
$top //= '.';

# the test files which are not about a single function
my %meta = map { $_ => 1 }
  qw(baremetal_edges memory_barrier minimal msvcrt slkm sprintf_s_exc);
# test names differing from the function name
my %alias = (strismixed_s => 'strismixedcase_s');

my @funcs;
for my $t (sort glob("$top/tests/test_*.c")) {
    my ($n) = $t =~ m{/test_(\w+)\.c$};
    next if $meta{$n};
    push @funcs, $alias{$n} // $n;
}

sub slurp {
    my $f = shift;
    open my $fh, '<', $f or die "$f: $!";
    local $/;
    my $s = <$fh>;
    # skip comments
    $s =~ s{/\*.*?\*/}{}gs;
    $s =~ s{//[^\n]*}{}g;
    return $s;
}
my $verify = join "\n", map { slurp($_) } glob("$top/tests/verify/*.c");
my %fuzz   = map { m{/fuzz_(\w+)\.c$} ? ($1 => slurp($_)) : () }
  glob("$top/tests/fuzz/fuzz_*.c");
my $fuzzall = join "\n", values %fuzz;

my (@unverified, @unfuzzed);
my ($nv, $nf) = (0, 0);
for my $f (@funcs) {
    # the public macro, or the _chk/_uchk worker with an explicit object size
    my $re = qr/(?<![A-Za-z0-9])_?\Q$f\E(?:_u?chk)?\s*\(/;
    if ($verify =~ $re) { $nv++ } else { push @unverified, $f }
    if ($fuzzall =~ $re) { $nf++ } else { push @unfuzzed, $f }
}
my $n = @funcs;
my $pv = $n ? 100 * $nv / $n : 0;
printf "verified: %d/%d functions (%.1f%%)\n", $nv, $n, $pv;
printf "fuzzed:   %d/%d functions (%.1f%%)\n", $nf, $n, $n ? 100 * $nf / $n : 0;
if ($verbose) {
    print "unverified: @unverified\n" if @unverified;
    print "unfuzzed: @unfuzzed\n"     if @unfuzzed;
}
if (defined $min && $pv < $min) {
    printf STDERR "verify coverage %.1f%% is below %s%%\n", $pv, $min;
    exit 1;
}
