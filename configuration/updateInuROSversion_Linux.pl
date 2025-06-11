my ($hostdir, $version) = @ARGV;
my ($vMajor,$vMinor,$vRelease,$vBuild) = split('\.', $version);
print $vMajor.$vMinor.$vRelease.$vBuild;


my $InuROSVersionFile = $workDir."include/Version.h";

my $packageFile = $hostdir."/package.xml";


open (FILE, $packageFile) or die "couldn't open $packageFile - $!";
my @lines = <FILE>;
close FILE;

open (FILE, ">$packageFile") or die "couldn't open $packageFile - $!";
foreach my $line (@lines)
{
   $line =~ s/<version>\s*(.*)/<version>$vMajor.$vMinor.$vRelease<\/version>/;
   printf FILE $line;
}
close FILE;

open (FILE, $InuROSVersionFile) or die "couldn't open $InuROSVersionFile - $!";

my @lines = <FILE>;

close FILE;

open (FILE, ">$InuROSVersionFile") or die "couldn't open $InuROSVersionFile for writing - $!"; 

foreach my $line (@lines)
{
   $line =~ s/(\#define INUROS_VERSION_1[^\d]+)\d+(.*)/$1$vMajor$2/;
   $line =~ s/(\#define INUROS_VERSION_2[^\d]+)\d+(.*)/$1$vMinor$2/;
   $line =~ s/(\#define INUROS_VERSION_3[^\d]+)\d+(.*)/$1$vRelease$2/;
   $line =~ s/(\#define INUROS_VERSION_4[^\d]+)\d+(.*)/$1$vBuild$2/;
   $line =~ s/\#define INUROS_VERSION_STR.+/#define INUROS_VERSION_STR "$vMajor.$vMinor.$vRelease.$vBuild"/;
   printf FILE $line;
}
close FILE;

