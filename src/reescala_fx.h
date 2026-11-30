#pragma once
/* reescala_fx.h — (v1.18) el efecto del reescalado de los videos (reescala.h), en el lenguaje de los de ReShade: lo
   compila y lo corre la cadena de efectos como a cualquier otro, el primero (efectos::kReescalado). No esta en la carpeta
   de efectos: su texto va aqui y efectos::rutaReescalado() lo deja en un fichero de la carpeta de ejecucion.

   Tres pases, con el paso `Paso` (pixeles de la captura por texel del video; menos de 1,15 = no se reescala). Con dos o mas
   pixeles por texel la recuperacion es exacta; con menos (v1.23: «toda resolucion menor a un monitor se debe reescalar»),
   aproximada. Y con `Fuente` (v1.23: una resolucion final mayor que la pantalla, 6K u 8K), el fondo de la cadena es mas
   grande que la captura, que llega repetida sin filtro: se lee pixel a pixel por su indice:
   1. Texeles: recupera cada texel del video. Lo que pinto el reproductor es bilineal entre los centros de sus texeles;
      dentro de cada celda (entre cuatro centros) hay al menos 2x2 pixeles, y con ellos el valor en la esquina (el texel)
      sale exacto, extrapolando. Se hace desde las cuatro celdas que tocan el texel y se promedia (la mitad de ruido de
      redondeo); si las cuatro no coinciden (ahi la imagen no es un estirado: el borde del video, unas letras), se queda
      la muestra del centro.
   2. Easu: el «Edge Adaptive Spatial Upsampling» de FidelityFX FSR 1.0 (AMD, licencia MIT), con sus cuentas, de los
      texeles a la pantalla. Y una red de seguridad: donde el pixel que llego no es el que daria la rejilla en bilineal
      (letras o interfaz pintadas a la resolucion de la pantalla, una rejilla mal medida), se deja el pixel que llego.
   3. Rcas: el «Robust Contrast Adaptive Sharpening» de FSR 1.0, con su freno de ruido, a la fuerza de `Nitidez`. */
namespace reescala {

inline const char *const kTextoFx = R"FX(
// OdysseyVK: el reescalado de los videos (src/reescala_fx.h). EASU y RCAS: FidelityFX FSR 1.0, (c) 2021 Advanced Micro
// Devices, Inc., licencia MIT.
uniform float Paso = 0.0;                      // pixeles de la captura por texel del video
uniform float Nitidez = 0.5;
uniform float2 Fuente = float2(0.0, 0.0);      // lo que mide la captura (0 = lo que mide el fondo: no hay resolucion final mayor)

#define TAM float2(BUFFER_WIDTH, BUFFER_HEIGHT)
// (v1.24) tres cuartos del fondo: con el paso 1 y el fondo a 6K, los texeles son los 3840 de la captura
#define TAM_TEXELES float2(BUFFER_WIDTH * 3 / 4 + 64, BUFFER_HEIGHT * 3 / 4 + 64)
#define PASO_MINIMO 1.15
#define PASO_EXACTO 1.99
// (v1.24) el paso 1: sin rejilla que recuperar (el video ya llega a la pantalla), cada pixel de la captura es un punto y
// EASU lo sube a un fondo mayor (6K, 8K)
#define SIN_PASO (Paso < PASO_MINIMO && (Paso < 0.99 || Paso > 1.01))

texture OdvkColor : COLOR;
sampler OdvkPunto { Texture = OdvkColor; MagFilter = POINT; MinFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };
texture OdvkTexeles { Width = BUFFER_WIDTH * 3 / 4 + 64; Height = BUFFER_HEIGHT * 3 / 4 + 64; Format = RGBA16F; };
sampler OdvkTexel { Texture = OdvkTexeles; MagFilter = POINT; MinFilter = POINT; MipFilter = POINT; AddressU = CLAMP; AddressV = CLAMP; };

void OdvkVS(in uint id : SV_VertexID, out float4 pos : SV_Position, out float2 uv : TEXCOORD)
{
	uv.x = (id == 2) ? 2.0 : 0.0;
	uv.y = (id == 1) ? 2.0 : 0.0;
	pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}

// lo que mide la captura. Con una resolucion final mayor que la pantalla el fondo es mas grande, y la captura llega a el
// repetida sin filtro: cada pixel suyo se lee tal cual por su indice
float2 TamFuente()
{
	return Fuente.x > 0.5 ? Fuente : TAM;
}
float3 LeePixel(float2 indice)
{
	float2 f = TamFuente();
	return tex2Dlod(OdvkPunto, float4((clamp(indice, float2(0.0, 0.0), f - 1.0) + 0.5) / f, 0.0, 0.0)).rgb;
}
// la captura en un punto cualquiera (en sus pixeles), bilineal entre sus cuatro pixeles: lo que pinto el reproductor
float3 LeeLineal(float2 p)
{
	float2 q = p - 0.5;
	float2 i = floor(q), f = q - i;
	return lerp(lerp(LeePixel(i), LeePixel(i + float2(1.0, 0.0)), f.x), lerp(LeePixel(i + float2(0.0, 1.0)), LeePixel(i + float2(1.0, 1.0)), f.x), f.y);
}
// donde cae el texel 0 (el primero a la derecha y debajo del centro de la captura) en la textura de texeles
float2 Desfase()
{
	return ceil(TamFuente() * 0.5 / Paso) + 2.0;
}
float3 LeeTexel(float2 k)
{
	return tex2Dlod(OdvkTexel, float4((k + Desfase() + 0.5) / TAM_TEXELES, 0.0, 0.0)).rgb;
}
// el texel visto desde una de sus cuatro celdas: `p`, el pixel de esa celda mas cerca del centro del texel; `hacia`, por
// donde se aleja (+1 o -1 en cada eje); `d`, lo que dista del centro. Bilineal dentro de la celda: se extrapola exacto
float3 DesdeCelda(float2 p, float2 hacia, float2 d)
{
	float3 v00 = LeePixel(p);
	float3 v10 = LeePixel(p + float2(hacia.x, 0.0));
	float3 v01 = LeePixel(p + float2(0.0, hacia.y));
	float3 v11 = LeePixel(p + hacia);
	float3 x0 = v00 + d.x * (v00 - v10);
	float3 x1 = v01 + d.x * (v01 - v11);
	return x0 + d.y * (x0 - x1);
}

float4 OdvkPS_Texeles(float4 pos : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
	if (SIN_PASO)
		return float4(0.0, 0.0, 0.0, 1.0);
	float2 tf = TamFuente();
	float2 k = floor(pos.xy) - Desfase();
	float2 c = tf * 0.5 + (k + 0.5) * Paso;   // el centro del texel, en pixeles de la captura
	if (c.x < -Paso || c.y < -Paso || c.x > tf.x + Paso || c.y > tf.y + Paso)
		return float4(0.0, 0.0, 0.0, 1.0);
	float3 centro = LeeLineal(c);
	if (Paso < PASO_EXACTO)
	{
		// con menos de dos pixeles por texel no hay 2x2 dentro de cada celda de donde extrapolar. La muestra del centro
		// es el texel mas un poco de sus vecinos: T + e·(T_izq + T_der - 2T), con e = a(1-a)/Paso y `a` lo que dista el
		// centro del pixel de antes. Se le quita ese poco con las muestras de los centros vecinos (primer orden)
		float2 a = frac(c - 0.5);
		float2 e = a * (1.0 - a) / Paso;
		float3 izq = LeeLineal(c - float2(Paso, 0.0)), der = LeeLineal(c + float2(Paso, 0.0));
		float3 arr = LeeLineal(c - float2(0.0, Paso)), aba = LeeLineal(c + float2(0.0, Paso));
		float3 t = centro - e.x * (izq + der - 2.0 * centro) - e.y * (arr + aba - 2.0 * centro);
		return float4(t, 1.0);
	}
	float2 a = ceil(c - 0.5), b = floor(c - 0.5);        // el pixel de despues del centro y el de antes
	float2 d1 = a + 0.5 - c, d2 = c - (b + 0.5);
	float3 q0 = DesdeCelda(a, float2(1.0, 1.0), d1);
	float3 q1 = DesdeCelda(float2(b.x, a.y), float2(-1.0, 1.0), float2(d2.x, d1.y));
	float3 q2 = DesdeCelda(float2(a.x, b.y), float2(1.0, -1.0), float2(d1.x, d2.y));
	float3 q3 = DesdeCelda(b, float2(-1.0, -1.0), d2);
	float3 medio = (q0 + q1 + q2 + q3) * 0.25;
	float3 abre = max(max(q0, q1), max(q2, q3)) - min(min(q0, q1), min(q2, q3));
	float w = saturate((max(abre.r, max(abre.g, abre.b)) - 0.04) / 0.08);
	return float4(lerp(medio, centro, w), 1.0);
}

float Luma2(float3 c)
{
	return c.b * 0.5 + (c.r * 0.5 + c.g);
}
// FsrEasuSetF
void EasuDireccion(inout float2 dir, inout float len, float w, float lA, float lB, float lC, float lD, float lE)
{
	float dc = lD - lC;
	float cb = lC - lB;
	float lenX = 1.0 / max(max(abs(dc), abs(cb)), 1.0e-5);
	float dirX = lD - lB;
	dir.x += dirX * w;
	lenX = saturate(abs(dirX) * lenX);
	lenX *= lenX;
	len += lenX * w;
	float ec = lE - lC;
	float ca = lC - lA;
	float lenY = 1.0 / max(max(abs(ec), abs(ca)), 1.0e-5);
	float dirY = lE - lA;
	dir.y += dirY * w;
	lenY = saturate(abs(dirY) * lenY);
	lenY *= lenY;
	len += lenY * w;
}
// FsrEasuTapF
void EasuToma(inout float3 aC, inout float aW, float2 off, float2 dir, float2 len, float lob, float clp, float3 c)
{
	float2 v;
	v.x = (off.x * dir.x) + (off.y * dir.y);
	v.y = (off.x * (-dir.y)) + (off.y * dir.x);
	v *= len;
	float d2 = min(v.x * v.x + v.y * v.y, clp);
	float wB = 0.4 * d2 - 1.0;
	float wA = lob * d2 - 1.0;
	wB *= wB;
	wA *= wA;
	wB = 1.5625 * wB - 0.5625;
	float w = wB * wA;
	aC += c * w;
	aW += w;
}

float4 OdvkPS_Easu(float4 pos : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
	float2 tf = TamFuente();
	float2 pc = pos.xy * tf / TAM;                 // este pixel del fondo, en pixeles de la captura
	float3 llego = LeeLineal(pc);
	if (SIN_PASO)
		return float4(llego, 1.0);
	float2 pp = (pc - tf * 0.5) / Paso - 0.5;
	float2 fp = floor(pp);
	pp -= fp;
	//    b c
	//  e f g h
	//  i j k l
	//    n o
	float3 b = LeeTexel(fp + float2(0.0, -1.0)), c = LeeTexel(fp + float2(1.0, -1.0));
	float3 e = LeeTexel(fp + float2(-1.0, 0.0)), f = LeeTexel(fp), g = LeeTexel(fp + float2(1.0, 0.0)), h = LeeTexel(fp + float2(2.0, 0.0));
	float3 i = LeeTexel(fp + float2(-1.0, 1.0)), j = LeeTexel(fp + float2(0.0, 1.0)), k = LeeTexel(fp + float2(1.0, 1.0)), l = LeeTexel(fp + float2(2.0, 1.0));
	float3 n = LeeTexel(fp + float2(0.0, 2.0)), o = LeeTexel(fp + float2(1.0, 2.0));
	float bL = Luma2(b), cL = Luma2(c), eL = Luma2(e), fL = Luma2(f), gL = Luma2(g), hL = Luma2(h);
	float iL = Luma2(i), jL = Luma2(j), kL = Luma2(k), lL = Luma2(l), nL = Luma2(n), oL = Luma2(o);
	float2 dir = float2(0.0, 0.0);
	float len = 0.0;
	EasuDireccion(dir, len, (1.0 - pp.x) * (1.0 - pp.y), bL, eL, fL, gL, jL);
	EasuDireccion(dir, len, pp.x * (1.0 - pp.y), cL, fL, gL, hL, kL);
	EasuDireccion(dir, len, (1.0 - pp.x) * pp.y, fL, iL, jL, kL, nL);
	EasuDireccion(dir, len, pp.x * pp.y, gL, jL, kL, lL, oL);
	float2 dir2 = dir * dir;
	float dirR = dir2.x + dir2.y;
	bool cero = dirR < (1.0 / 32768.0);
	dirR = cero ? 1.0 : 1.0 / sqrt(dirR);
	dir.x = cero ? 1.0 : dir.x;
	dir *= dirR;
	len = len * 0.5;
	len *= len;
	float estira = (dir.x * dir.x + dir.y * dir.y) / max(abs(dir.x), abs(dir.y));
	float2 len2 = float2(1.0 + (estira - 1.0) * len, 1.0 - 0.5 * len);
	float lob = 0.5 + ((1.0 / 4.0 - 0.04) - 0.5) * len;
	float clp = 1.0 / lob;
	float3 min4 = min(min(f, g), min(j, k));
	float3 max4 = max(max(f, g), max(j, k));
	float3 aC = float3(0.0, 0.0, 0.0);
	float aW = 0.0;
	EasuToma(aC, aW, float2(0.0, -1.0) - pp, dir, len2, lob, clp, b);
	EasuToma(aC, aW, float2(1.0, -1.0) - pp, dir, len2, lob, clp, c);
	EasuToma(aC, aW, float2(-1.0, 1.0) - pp, dir, len2, lob, clp, i);
	EasuToma(aC, aW, float2(0.0, 1.0) - pp, dir, len2, lob, clp, j);
	EasuToma(aC, aW, float2(0.0, 0.0) - pp, dir, len2, lob, clp, f);
	EasuToma(aC, aW, float2(-1.0, 0.0) - pp, dir, len2, lob, clp, e);
	EasuToma(aC, aW, float2(1.0, 1.0) - pp, dir, len2, lob, clp, k);
	EasuToma(aC, aW, float2(2.0, 1.0) - pp, dir, len2, lob, clp, l);
	EasuToma(aC, aW, float2(2.0, 0.0) - pp, dir, len2, lob, clp, h);
	EasuToma(aC, aW, float2(1.0, 0.0) - pp, dir, len2, lob, clp, g);
	EasuToma(aC, aW, float2(1.0, 2.0) - pp, dir, len2, lob, clp, o);
	EasuToma(aC, aW, float2(0.0, 2.0) - pp, dir, len2, lob, clp, n);
	float3 subido = min(max4, max(min4, aC / aW));
	// la red de seguridad: si este pixel no es el que da la rejilla en bilineal, aqui la imagen no es el video estirado
	float3 segun = lerp(lerp(f, g, pp.x), lerp(j, k, pp.x), pp.y);
	float3 falla = abs(segun - llego);
	float w = saturate((max(falla.r, max(falla.g, falla.b)) - 0.012) / 0.02);
	return float4(lerp(subido, llego, w), 1.0);
}

// FsrRcasF, con FSR_RCAS_DENOISE
float4 OdvkPS_Rcas(float4 pos : SV_Position, float2 uv : TEXCOORD) : SV_Target
{
	float2 q = pos.xy / TAM, px = 1.0 / TAM;
	float3 e = tex2Dlod(OdvkPunto, float4(q, 0.0, 0.0)).rgb;
	if (Nitidez <= 0.001)
		return float4(e, 1.0);
	float3 b = tex2Dlod(OdvkPunto, float4(q + float2(0.0, -px.y), 0.0, 0.0)).rgb;
	float3 d = tex2Dlod(OdvkPunto, float4(q + float2(-px.x, 0.0), 0.0, 0.0)).rgb;
	float3 f = tex2Dlod(OdvkPunto, float4(q + float2(px.x, 0.0), 0.0, 0.0)).rgb;
	float3 h = tex2Dlod(OdvkPunto, float4(q + float2(0.0, px.y), 0.0, 0.0)).rgb;
	float bL = Luma2(b), dL = Luma2(d), eL = Luma2(e), fL = Luma2(f), hL = Luma2(h);
	float nz = 0.25 * bL + 0.25 * dL + 0.25 * fL + 0.25 * hL - eL;
	float rango = max(max(max(bL, dL), max(eL, fL)), hL) - min(min(min(bL, dL), min(eL, fL)), hL);
	nz = saturate(abs(nz) / max(rango, 1.0e-5));
	nz = -0.5 * nz + 1.0;
	float3 mn4 = min(min(b, d), min(f, h));
	float3 mx4 = max(max(b, d), max(f, h));
	float3 hitMin = min(mn4, e) / max(4.0 * mx4, 1.0e-5);
	float3 hitMax = (1.0 - max(mx4, e)) / min(4.0 * mn4 - 4.0, -1.0e-5);
	float3 lobeC = max(-hitMin, hitMax);
	float lobe = max(-0.1875, min(max(lobeC.r, max(lobeC.g, lobeC.b)), 0.0)) * saturate(Nitidez);
	lobe *= nz;
	float rcpL = 1.0 / (4.0 * lobe + 1.0);
	return float4((lobe * b + lobe * d + lobe * h + lobe * f + e) * rcpL, 1.0);
}

technique OdysseyVK_Reescalado
{
	pass Texeles { VertexShader = OdvkVS; PixelShader = OdvkPS_Texeles; RenderTarget = OdvkTexeles; }
	pass Easu { VertexShader = OdvkVS; PixelShader = OdvkPS_Easu; }
	pass Rcas { VertexShader = OdvkVS; PixelShader = OdvkPS_Rcas; }
}
)FX";

}  // namespace reescala
