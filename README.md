<div align="center">

<img src="docs/banner.png" alt="Moni Quick 2.2 beta. Todos tus monitores, desde un solo programa." width="100%">

**Brillo, contraste, color, resolución y crosshair de todos tus monitores en un solo programa.**<br>
Funciona con monitores de cualquier marca que admitan DDC/CI. Un único `.exe` para Windows, sin instalar nada.

<img src="docs/b-version.svg" alt="versión 2.2.0 beta"> <img src="docs/b-windows.svg" alt="Windows 10 y 11"> <img src="docs/b-peso.svg" alt="un .exe de 0.7 MB"> <img src="docs/b-codigo.svg" alt="C++17"> <img src="docs/b-red.svg" alt="no usa internet">

<a href="https://ko-fi.com/keconken"><img src="docs/kofi.svg" alt="Invítame un café en Ko-fi" height="40"></a>

</div>

> [!WARNING]
> Moni Quick está en beta. Puede tener errores. Si algo falla, abre un [issue](../../issues) con el modelo de tu monitor.

## ¿Cómo se instala?
No se instala:

1. Descarga `MoniQuick.exe` desde [Releases](../../releases).
2. Ábrelo. Tus monitores aparecen solos.
3. Si Windows avisa, pulsa **Más información > Ejecutar de todas formas**. Sale porque el programa no está firmado.

> [!TIP]
> ¿Un monitor no responde? Activa **DDC/CI** en su menú y pulsa Reintentar. Algunas TV, docks y adaptadores no lo permiten.

## Un vistazo
<img src="docs/monitores.png" alt="Tres monitores con su brillo, contraste, resolución, imagen y color" width="100%">

<table>
<tr>
<td width="50%"><img src="docs/crosshair.png" alt="Editor del crosshair en pantalla"></td>
<td width="50%"><img src="docs/ajustes.png" alt="Ajustes de apariencia, comportamiento, modos y atajos"></td>
</tr>
<tr>
<td align="center">Crosshair a tu medida</td>
<td align="center">Ajustes, modos y atajos</td>
</tr>
</table>

## Dos temas
<img src="docs/tema-oled.png" alt="Tema Negro OLED con la mascota de Moni Quick" width="100%">

<img src="docs/tema-cristal.png" alt="Tema Cristal, transparente, con el fondo desenfocado" width="100%">

Los dos aceptan el color que quieras, y en Cristal también eliges la transparencia.

## Un modo para cada momento
<img src="docs/modos.png" alt="Día 200 nits, Trabajo 120 nits, Noche 50 nits" width="100%">

Un clic y todos los monitores cambian. Moni Quick calcula el valor de cada panel para que queden parecidos entre sí. Otro clic los deja como estaban. Puedes cambiar los nits y la calidez de cada modo, o encender la noche por horario.

## ¿Qué hace?
| | |
|---|---|
| **Detección propia** | Le pregunta a cada monitor qué admite y muestra solo eso |
| **Todos a la vez** | Mueve el brillo de todos y conserva la diferencia entre ellos |
| **Perfiles** | Guarda tus valores con nombre y aplícalos con un atajo |
| **Pantalla** | Resolución y frecuencia por monitor. Si no confirmas en 15 segundos, vuelve sola |
| **Crosshair** | Forma, color, tamaño y posición, o tu propia imagen |
| **Portátiles** | También controla el brillo de la pantalla integrada |
| **Apariencia** | Negro OLED o Cristal, con el color que quieras |

<details>
<summary><b>Atajos de teclado</b></summary>

| Atajo | Acción |
|---|---|
| `Ctrl + Alt + D` / `T` / `N` | Día, Trabajo, Noche |
| `Ctrl + Alt + X` | Mostrar u ocultar el crosshair en pantalla |
| `Ctrl + Alt + Re Pág` / `Av Pág` | Subir o bajar el brillo de todos |
| `Ctrl + Alt + F1` a `F9` | Perfiles 1 a 9 |

Menos los de perfiles, todos se cambian en Ajustes.
</details>

## Crosshair nativo en ASUS ROG
<img src="docs/nativo.png" alt="Crosshair, temporizador y contador de FPS nativos del monitor" width="75%">

En los ROG compatibles puedes activar el crosshair, el temporizador y el contador de FPS **del propio monitor**. Siguen ahí con el programa cerrado. La forma, el tamaño y el color los fija ASUS.

## ¿Con qué monitores funciona?
**Con monitores de cualquier marca**, siempre que admitan DDC/CI, que es lo normal en los actuales. Moni Quick le pregunta a cada uno qué se puede cambiar y arma los controles con eso.

Lo creé a partir de los míos, así que estos tres tienen además funciones propias de su modelo:

| Monitor | Extras |
|---|---|
| ASUS ROG Strix XG249CM | GameVisual, Shadow Boost, crosshair, temporizador y contador de FPS |
| BenQ MOBIUZ EX240 | Black eQualizer, filtro de luz azul y color por tono |
| Samsung LS24D300G | Nitidez |

¿Lo probaste en otro? Cuéntame en un [issue](../../issues) qué modelo es y cómo te fue. Con eso puedo agregar sus funciones.

## Preguntas frecuentes
**¿El crosshair se ve en todos los juegos?**
El de pantalla se ve en ventana o ventana sin bordes, no en pantalla completa exclusiva.

**¿Me pueden banear por usarlo?**
Moni Quick no toca el juego, pero algunos juegos y torneos prohíben estas ayudas. Revisa sus reglas.

**¿Los nits son exactos?**
No, son aproximados. Para afinarlos, escribe el máximo de tu panel en el menú `···` del monitor.

**¿Qué son las funciones sin identificar?**
Códigos que tu monitor declara y nadie documenta. Vienen ocultas. Úsalas bajo tu responsabilidad.

**¿Dónde guarda mis datos?**
En `%APPDATA%\MoniQuick`, en tu PC.

## ¿Cómo se compila?
En Linux o WSL:

```bash
sudo apt install g++-mingw-w64-x86-64
bash src/build.sh         # MoniQuick.exe
bash src/build.sh demo    # además Demo.exe, con monitores simulados
```

El banner y las insignias salen de [`docs/diseno`](docs/diseno).

## Apoya el proyecto
Hago estas herramientas en mi tiempo libre y las comparto gratis. Si Moni Quick te sirve, puedes invitarme un café: me ayuda y me motiva a seguir creando más.

<a href="https://ko-fi.com/keconken"><img src="docs/kofi.svg" alt="Invítame un café en Ko-fi" height="40"></a>

¿Sin café? Una estrella al repositorio o compartirlo con un amigo también ayuda.

## Créditos
La mascota, el banner y el icono son propios. Las fuentes, librerías y proyectos consultados están en [THIRD_PARTY.md](THIRD_PARTY.md), y los cambios de cada versión en el [CHANGELOG](src/CHANGELOG.md).

Hecho por [@kconken16](https://github.com/kconken16) con ayuda de Claude. Sin relación con ASUS, BenQ ni Samsung.
