Name:           safeclib
Version:        3.17
Release:        2%{?dist}
Summary:        Safe C Library, the C11 Annex K bounds-checking functions

License:        MIT
URL:            https://github.com/rurban/safeclib
Source0:        %{url}/releases/download/v%{version}/%{name}-%{version}.tar.xz
# t_gmtime_s, t_localtime_s failed without tzdata in the buildroot
Patch0:         %{name}-3.17-tz-errno.patch

BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  perl-interpreter

%global _description %{expand:
The Safe C Library implements the C11 Annex K "Bounds-checking
interfaces" (memcpy_s, strcpy_s, sprintf_s, ...), plus many extensions
for strings, wide strings and UTF-8 (the separate libsafecu8), with
runtime constraint handlers and compile-time size checks.}

%description %_description

%package        devel
Summary:        Development files for %{name}
Requires:       %{name}%{?_isa} = %{version}-%{release}

%description    devel %_description

This package contains the headers and the pkg-config file.

%package        tools
Summary:        check_for_unsafe_apis, a scanner for unsafe C API calls
Requires:       perl-interpreter
BuildArch:      noarch

%description    tools
check_for_unsafe_apis scans C source files for calls to the unsafe
libc functions which have a safeclib _s replacement.

%prep
%autosetup -p1

%build
%configure --disable-static --disable-doc --disable-Werror
%make_build

%install
%make_install
find %{buildroot} -name '*.la' -delete

%check
%make_build check

%files
%license COPYING
%doc README.md ChangeLog
%{_libdir}/libsafec.so.3{,.*}
%{_libdir}/libsafecu8.so.0{,.*}

%files devel
%{_includedir}/safeclib/
%{_libdir}/libsafec.so
%{_libdir}/libsafecu8.so
%{_libdir}/pkgconfig/libsafec.pc

%files tools
%{_bindir}/check_for_unsafe_apis

%changelog
* Fri Jan 01 2027 Reini Urban <reini.urban@gmail.com> - 3.17-2
- Fix gmtime_s and localtime_s errno without tzdata (failed %%check)

* Fri Jan 01 2027 Reini Urban <reini.urban@gmail.com> - 3.17-1
- Initial package
