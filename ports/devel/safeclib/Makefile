PORTNAME=	safeclib
DISTVERSION=	3.17
CATEGORIES=	devel security
MASTER_SITES=	https://github.com/rurban/safeclib/releases/download/v${DISTVERSION}/

MAINTAINER=	reini.urban@gmail.com
COMMENT=	Safe C Library, the C11 Annex K bounds-checking functions
WWW=		https://github.com/rurban/safeclib

LICENSE=	MIT
LICENSE_FILE=	${WRKSRC}/COPYING

USES=		gmake libtool pathfix perl5 shebangfix tar:xz
USE_LDCONFIG=	yes
USE_PERL5=	run
SHEBANG_FILES=	scripts/check_for_unsafe_apis

GNU_CONFIGURE=	yes
CONFIGURE_ARGS=	--disable-doc \
		--disable-static \
		--disable-Werror

INSTALL_TARGET=	install-strip
TEST_TARGET=	check

# isfinite and signbit are libm functions on FreeBSD
LIBS+=		-lm

.include <bsd.port.mk>
