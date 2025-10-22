import kotlin.random.Random

open class Human(
    val name: String,
    initialAge: Int,
    override var speed: Double
) : Movable {

    override var x: Double = 0.0
    override var y: Double = 0.0
    var age: Int = initialAge
        set(value) {
            field = if (value >= 0) value else run {
                println("возраст не может быть отрицательным")
                field
            }
        }

    override fun move() {
        x += Random.nextDouble(-speed, speed)
        y += Random.nextDouble(-speed, speed)
        println("$name, $age лет. позиция: (${String.format("%.1f", x)}, ${String.format("%.1f", y)})")
    }
}
