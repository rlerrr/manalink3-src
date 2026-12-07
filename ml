#!/usr/bin/perl

use strict;
use warnings;
use feature ':5.10';

$| = 1;

my $esc = "\033";

my $black = "${esc}[30m";
my $darkgrey = "${esc}[1;30m";
my $darkred = "${esc}[31m";
my $red = "${esc}[1;31m";
my $darkgreen = "${esc}[32m";
my $green = "${esc}[1;32m";
my $darkyellow = "${esc}[33m";
my $yellow = "${esc}[1;33m";
my $darkblue = "${esc}[34m";
my $blue = "${esc}[1;34m";
my $darkpurple = "${esc}[35m";
my $purple = "${esc}[1;35m";
my $darkcyan = "${esc}[36m";
my $cyan = "${esc}[1;36m";
my $grey = "${esc}[37m";
my $white = "${esc}[1;37m";

if ($ENV{TERM} =~ /256color/)
{
  $darkgrey = "${esc}[38;05;239m";
  $darkgreen = "${esc}[38;05;28m";
  $green = "${esc}[38;05;46m";
  $darkyellow = "${esc}[38;05;94m";
  $darkblue = "${esc}[38;05;21m";
  $darkpurple = "${esc}[38;05;91m";
  $purple = "${esc}[38;05;201m";
  $darkcyan = "${esc}[38;05;30m";
}
my $gray = $grey;
my $darkgray = $darkgrey;

my $normal = "${esc}[0m";

my $makelog = undef;

sub colorout
{
  defined $makelog and say $makelog @_;
  say colorize(@_);
}

my $dying_because_compiling_exists = 0;
sub my_atexit
{
  if (!$dying_because_compiling_exists)
    {
      my @del = glob("*.pp cards/*.pp");
      if (-f "out.target_macros.h")
	{
	  push @del, "out.target_macros.h";
	}
      if (-f "out.buffer_data.h")
	{
	  push @del, "out.buffer_data.h";
	}
      if (-f "out.buffer_data.instantiate.h")
	{
	  push @del, "out.buffer_data.instantiate.h";
	}
      if (-f "instantiate.cpp")
	{
	  push @del, "instantiate.cpp";
	}
      if (-f ".makecount")
	{
	  push @del, ".makecount";
	}

      if (scalar @del > 0)
	{
	  defined $makelog and say $makelog "rm ", join(' ', @del);
	  say $darkgrey, "rm ", join(' ', @del), $normal;
	  foreach my $f (@del)
	    {
	      unlink $f or warn "Couldn't unlink $f: $!";
	    }
	}

      unlink ".compiling";
    }
}

sub my_interrupt
{
  $SIG{INT} = "DEFAULT";
  exit 130;	# will run my_atexit()
}

END { my_atexit(); }
$SIG{INT} = \&my_interrupt;

if (-f '.compiling')
  {
    $dying_because_compiling_exists = 1;
    die ".compiling exists";
  }

open(my $compiling, '>', '.compiling') or die "can't create .compiling";
print $compiling "\n";
close($compiling);

open($makelog, '>', '.makelog') or die "can't create .makelog";
print $makelog "-*- mode: compilation -*-\n\n";

# Matching strings
my $filename=qr%[a-zA-Z_0-9./]+%;

my @pats =
    (
     #commands
     qr%^\s*([0-9]+: )?(ccache )?(\./)?(i686-w64-mingw32-|x86_64-w64-mingw32-)?(gcc|g\+\+|clang|bison|flex|sed|mv|echo|touch|for|done|if|else|fi|c[dp]|m4|find|rm|chmod|dlltool|objcopy|preprocess|make-target-macros|make-buffer-data)(\.(exe|pl))?($|[ \\t].*)%
     => $darkgrey,

     #make
     qr%^make(\[[0-9]+\])?:.*%
     => $cyan,

     #note
     qr%\bnote: .*%
     => $blue,

     #omit_pragma_caret="($pat_note)\\n [ \t]*#[ \t]*pragma[ \t]+message[ \t].*\\n[ \t~^]*"
     #omit_pragma_caret="($pat_note)\\r?\\n\\r? #"

     #warning
     qr%\bwarning:.*%
     => $yellow,

     #error
     qr%\berror:.*%
     => $red,

     #context
     qr%^($filename: In (?:(?:static )?member )?function ['`])(.*?)(':)$%
     => "${darkpurple}\$1${purple}\$2${darkpurple}\$3",
     qr%^$filename: (In lambda function|At global scope):$%
     => $darkpurple,

     #caret
     qr%^([ ~]*)(\^[ ^]*)([ ~]*)$%
     => "${darkblue}\$1${green}\$2${darkblue}\$3",
     qr%^ *~[ ~]*$%
     => $darkblue,

     #source for caret
     qr%"^ .*$%
     => $darkyellow,

     #filename, line, column
     qr%^($filename):([0-9]+):([0-9]+):%
     => "$green\$1$darkgrey:$cyan\$2$darkgrey:$darkcyan\$3$darkgrey:"
    );

if (scalar @ARGV >= 1
    && $ARGV[0] eq "--test-color")
{
  say "${black}black${normal}\t${darkgrey}dgrey${normal}\t${esc}[30m30${normal}\t${esc}[1;30m1;30${normal}";
  say "${darkred}dred${normal}\t${red}red${normal}\t${esc}[31m31${normal}\t${esc}[1;31m1;31${normal}";
  say "${darkgreen}dgreen${normal}\t${green}green${normal}\t${esc}[32m32${normal}\t${esc}[1;32m1;32${normal}";
  say "${darkyellow}dyellow${normal}\t${yellow}yellow${normal}\t${esc}[33m33${normal}\t${esc}[1;33m1;33${normal}";
  say "${darkblue}dblue${normal}\t${blue}blue${normal}\t${esc}[34m34${normal}\t${esc}[1;34m1;34${normal}";
  say "${darkpurple}dpurple${normal}\t${purple}purple${normal}\t${esc}[35m35${normal}\t${esc}[1;35m1;35${normal}";
  say "${darkcyan}dcyan${normal}\t${cyan}cyan${normal}\t${esc}[36m36${normal}\t${esc}[1;36m1;36${normal}";
  say "${grey}grey${normal}\t${white}white${normal}\t${esc}[37m37${normal}\t${esc}[1;37m1;37${normal}";
  print "\n";

  foreach my $i (0..255)
  {
    if ($i == 8
	|| $i == 244)
    {
      print "\n";
    }

    if ($i >= 16
	&& $i <= 232
	&& ($i - 16) % 6 == 0)
    {
      print "\n";
      if (($i - 16) % 36 == 0)
      {
	print "\n";
      }
    }
    print "${esc}[38;05;${i}m$i${normal}\t";
  }
  print "\n";

  exit 0;
}

sub colorize
{
  my $line = shift;

  for (my $i = 0; $i <= $#pats; $i += 2)
  {
    my $pat = $pats[$i];
    my $repl = $pats[$i + 1];
    if ($repl =~ /^\033\[[0-9;]+m$/)
    { # simple replacement with a color
      $line =~ s/($pat)/${repl}$1${normal}/;
    }
    else
    { # explicit replacement
      $repl = '"' . $repl . $normal . '"';
      $line =~ s/$pat/$repl/ee;
    }
  }

  return $line;
}

my @delayed;
my $pragma_msg;

my $debug = 0;

if ((`pwd` =~ m,/src/(rl|manalink)\b,)
    && $ENV{PATH} !~ m,mingw,i)
  {
    $ENV{PATH} = "/c/MinGW/bin:" . $ENV{PATH};
  }

$ENV{LC_ALL} = 'C';
$ENV{BINPREFIX} = 'i686-w64-mingw32-';
$ENV{NO_BOOST} = 0;
$ENV{ASM} = '$(BASEDIR)/yasm.exe';
$ENV{INSTALLDIR2} = '$(BASEDIR)/pristine';
$ENV{NO_DIAGNOSTICS_SHOW_CARET} = 1;

$SIG{PIPE} = "IGNORE";
open(my $make, 'make ' . join(' ', @ARGV) . ' 2>&1|') or die "can't fork for make pipe: $!";
while (<$make>)
{
  s/[\n\r]+$//;
  colorout $_;
}
close $make;
my $rval = $?;
close $makelog;

exit $rval >> 8;
